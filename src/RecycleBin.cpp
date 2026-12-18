#include "RecycleBin.h"
#include <algorithm>
#include <cfloat>

static constexpr size_t INVALID_SYM = static_cast<size_t>(-1);

void PermanentRecycleBin::push_top(RecycleRecord rec){
    ram_stack.push_back(std::move(rec));
}

RecycleRecord PermanentRecycleBin::pop_top(){
    if(ram_stack.empty()){
        if(swapped_out_count > 0)
            throw runtime_error("Required recycle bin record is swapped to disk; run 'restore <x>' first");
        throw runtime_error("Permanent recycle bin is empty");
    }
    RecycleRecord top = std::move(ram_stack.back());
    ram_stack.pop_back();
    return top;
}

void PermanentRecycleBin::clear(){
    ram_stack.clear();
    swapped_out_count = 0;
}

void TempRecycleBin::push(RecycleRecord rec){
    stack.push_back(std::move(rec));
}

RecycleRecord TempRecycleBin::pop(){
    if(stack.empty()) throw runtime_error("Temporary recycle bin is empty");
    RecycleRecord top = std::move(stack.back());
    stack.pop_back();
    return top;
}

void TempRecycleBin::clear(){
    stack.clear();
}

EnvMetaSnapshot snapshot_env_meta(const environment& e){
    EnvMetaSnapshot s;
    s.symbol_start = e.symbol_start;
    s.rule_start = e.rule_start;
    s.target = e.target;
    s.parent_prove = e.parent_prove;
    s.proven = e.proven;
    s.assumed_vars = e.assumed_vars;
    return s;
}

vector<EnvMetaSnapshot> snapshot_stack_meta(const ve& stack){
    vector<EnvMetaSnapshot> out;
    out.reserve(stack.size());
    for(const auto& e:stack) out.push_back(snapshot_env_meta(e));
    return out;
}

void apply_env_meta(environment& dst, const EnvMetaSnapshot& snap){
    dst.symbol_start = snap.symbol_start;
    dst.rule_start = snap.rule_start;
    dst.target = snap.target;
    dst.parent_prove = snap.parent_prove;
    dst.proven = snap.proven;
    dst.assumed_vars = snap.assumed_vars;
}

SavedSlice capture_slice(size_t sym_start, size_t rule_start){
    SavedSlice sl;
    sl.sym_start = sym_start;
    sl.rule_start = rule_start;

    for(size_t rid = rule_start; rid < rule_table.size(); ++rid){
        SavedRuleEntry re;
        re.rule_id = rid;
        if(rule_table[rid] == rule_map.end()){
            re.is_deleted = true;
            sl.rules.push_back(std::move(re));
            continue;
        }
        re.lhs = rule_table[rid]->first.LHS;
        re.rhs = rule_table[rid]->first.RHS;
        re.priority = rule_table[rid]->first.priority;
        if(auto sit = rule_slot_placeholders.find(rid); sit != rule_slot_placeholders.end()){
            re.has_slots = true;
            re.slots = sit->second;
        }
        if(auto rit = rule_to_symbol.find(rid); rit != rule_to_symbol.end()){
            re.has_rev_sym = true;
            re.rev_sym = rit->second;
        }
        sl.rules.push_back(std::move(re));
    }

    for(size_t sid = sym_start; sid < symbol_table.size(); ++sid){
        SavedSymbolEntry se;
        se.sym_id = sid;
        if(symbol_table[sid].name.empty()){
            se.is_deleted = true;
            se.type = symbol_table[sid].type;
            sl.symbols.push_back(std::move(se));
            continue;
        }
        se.name = symbol_table[sid].name;
        se.type = symbol_table[sid].type;
        if(auto rit = symbol_to_rule.find(sid); rit != symbol_to_rule.end()){
            se.has_rule = true;
            se.rule_id = rit->second;
        }
        if(auto cit = cr_patterns.find(sid); cit != cr_patterns.end()){
            se.has_cr = true;
            se.cr_pat = cit->second;
        }
        if(auto rmit = raw_macro_defs.find(sid); rmit != raw_macro_defs.end()){
            se.has_raw = true;
            se.raw_def = rmit->second;
        }
        if(auto lit = long_names.find(sid); lit != long_names.end()){
            se.has_long = true;
            se.long_name = lit->second;
        }
        if(auto ait = ast_table.find(sid); ait != ast_table.end() && ait->second){
            se.ast = copy_ast(ait->second.get());
        }
        if(auto vit = var_table.find(sid); vit != var_table.end()){
            se.has_var = true;
            se.var_sum = vit->second;
        }
        sl.symbols.push_back(std::move(se));
    }
    return sl;
}

void restore_slice(const SavedSlice& slice){
    if(symbol_table.size() != slice.sym_start || rule_table.size() != slice.rule_start)
        throw runtime_error("Recycle bin slice index mismatch during restore");

    for(const auto& re:slice.rules){
        size_t rid = rule_table.size();
        if(rid != re.rule_id) throw runtime_error("Rule ID mismatch during slice restore");
        if(re.is_deleted){
            rule_table.push_back(rule_map.end());
            continue;
        }
        production_rule pr(re.lhs, re.rhs, re.priority);
        auto [it, inserted] = rule_map.insert({pr, rid});
        if(!inserted) throw runtime_error("Duplicate production rule encountered during slice restore");
        rule_table.push_back(it);
        if(re.has_slots) rule_slot_placeholders[rid] = re.slots;
        if(re.has_rev_sym) rule_to_symbol[rid] = re.rev_sym;
    }

    for(const auto& se:slice.symbols){
        size_t sid = symbol_table.size();
        if(sid != se.sym_id) throw runtime_error("Symbol ID mismatch during slice restore");
        if(se.is_deleted){
            symbol_table.emplace_back("", se.type);
            continue;
        }
        symbol_table.emplace_back(se.name, se.type);
        if(sid >= 6) symbol_map[se.name] = sid;
        if(se.has_rule) symbol_to_rule[sid] = se.rule_id;
        if(se.has_cr) cr_patterns[sid] = se.cr_pat;
        if(se.has_raw) raw_macro_defs[sid] = se.raw_def;
        if(se.has_long) long_names[sid] = se.long_name;
        if(se.ast) ast_table[sid] = copy_ast(se.ast.get());
        if(se.has_var) var_table[sid] = se.var_sum;
    }
}

void pop_active_env_recorded(ve& stack, vector<RecycleRecord>* out_destroyed){
    if(stack.size() <= 1) throw runtime_error("Cannot pop bottommost root environment");
    if(out_destroyed){
        RecycleRecord rec;
        rec.kind = RecycleKind::DestroyedEnv;
        rec.env_meta = snapshot_env_meta(stack.back());
        rec.slice = capture_slice(stack.back().symbol_start, stack.back().rule_start);
        out_destroyed->push_back(std::move(rec));
    }
    pop_active_env(stack);
}

size_t mark_proven_and_cascade_recorded(ve& stack, size_t sym_id, vector<RecycleRecord>* out_destroyed){
    if(stack.empty()) throw runtime_error("Environment stack is empty");
    stack.back().proven.insert(sym_id);
    size_t popped = 0;
    while(stack.size() > 1 && stack.back().target != INVALID_SYM &&
          stack.back().proven.count(stack.back().target)){
        size_t to_prove = stack.back().parent_prove;
        pop_active_env_recorded(stack, out_destroyed);
        ++popped;
        if(to_prove != INVALID_SYM) stack.back().proven.insert(to_prove);
    }
    return popped;
}

static void apply_priority_sequence(const vector<PriorityDelta>& prios, bool forward){
    vector<production_rule> rules;
    rules.reserve(prios.size());
    for(const auto& pd:prios){
        if(pd.rule_id >= rule_table.size()) throw runtime_error("Invalid rule_id in priority undo/redo");
        production_rule pr = rule_table[pd.rule_id]->first;
        pr.priority = forward ? pd.new_prio : pd.old_prio;
        rules.push_back(std::move(pr));
        rule_map.erase(rule_table[pd.rule_id]);
    }
    for(size_t i=0; i<prios.size(); ++i){
        auto [new_it, inserted] = rule_map.insert({rules[i], prios[i].rule_id});
        if(!inserted) throw runtime_error("Priority collision during priority restore");
        rule_table[prios[i].rule_id] = new_it;
    }
}

void undo_last_command(ve& env_stack, vector<HistoryRecord>& history, size_t& cursor,
                       PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin){
    if(cursor == 0) throw runtime_error("Nothing to undo");
    const HistoryRecord& h = history[cursor - 1];
    if(perm_bin.ram_stack.size() < h.perm_pushed){
        if(perm_bin.swapped_out_count > 0)
            throw runtime_error("Cannot undo: required recycle bin records are swapped to disk; run 'restore <x>' first");
        throw runtime_error("Insufficient records in permanent recycle bin for undo");
    }

    // 1. Reverse permanent-bin destructions in LIFO order before rolling back any created slice.
    for(size_t i=0; i<h.perm_pushed; ++i){
        RecycleRecord rec = perm_bin.pop_top();
        if(rec.kind == RecycleKind::DestroyedEnv){
            environment restored;
            apply_env_meta(restored, rec.env_meta);
            restore_slice(rec.slice);
            env_stack.push_back(std::move(restored));
        }else if(rec.kind == RecycleKind::ReplacedAst){
            RecycleRecord mirror;
            mirror.kind = RecycleKind::ReplacedAst;
            mirror.sym_id = rec.sym_id;
            if(auto it = ast_table.find(rec.sym_id); it != ast_table.end() && it->second)
                mirror.ast = std::move(it->second);
            temp_bin.push(std::move(mirror));
            if(rec.ast){
                ast_table[rec.sym_id] = std::move(rec.ast);
                compute_var_summary(rec.sym_id);
            }
        }else if(rec.kind == RecycleKind::ErasedProven){
            for(size_t fi:rec.frame_indices){
                if(fi < env_stack.size()) env_stack[fi].proven.insert(rec.sym_id);
            }
            temp_bin.push(std::move(rec));
        }else if(rec.kind == RecycleKind::PriorityBatch){
            apply_priority_sequence(rec.prios, false);
            temp_bin.push(std::move(rec));
        }else if(rec.kind == RecycleKind::DeletedObject){
            for(const auto& re:rec.del_rules){
                if(re.rule_id >= rule_table.size() || rule_table[re.rule_id] != rule_map.end())
                    throw runtime_error("Rule slot mismatch while undoing delete-object");
                production_rule pr(re.lhs, re.rhs, re.priority);
                auto [it, inserted] = rule_map.insert({pr, re.rule_id});
                if(!inserted) throw runtime_error("Duplicate production rule while undoing delete-object");
                rule_table[re.rule_id] = it;
                if(re.has_slots) rule_slot_placeholders[re.rule_id] = re.slots;
                if(re.has_rev_sym) rule_to_symbol[re.rule_id] = re.rev_sym;
            }
            for(const auto& se:rec.del_symbols){
                if(se.sym_id >= symbol_table.size() || !symbol_table[se.sym_id].name.empty())
                    throw runtime_error("Symbol slot mismatch while undoing delete-object");
                symbol_table[se.sym_id] = symbol(se.name, se.type);
                if(se.sym_id >= 6) symbol_map[se.name] = se.sym_id;
                if(se.has_rule) symbol_to_rule[se.sym_id] = se.rule_id;
                if(se.has_cr) cr_patterns[se.sym_id] = se.cr_pat;
                if(se.has_raw) raw_macro_defs[se.sym_id] = se.raw_def;
                if(se.has_long) long_names[se.sym_id] = se.long_name;
                if(se.ast) ast_table[se.sym_id] = copy_ast(se.ast.get());
                if(se.has_var) var_table[se.sym_id] = se.var_sum;
            }
            if(rec.del_proven_sym != static_cast<size_t>(-1)){
                for(size_t fi:rec.del_proven_frames){
                    if(fi < env_stack.size()) env_stack[fi].proven.insert(rec.del_proven_sym);
                }
            }
            temp_bin.push(std::move(rec));
        }
    }

    // 2. Roll back any created stack frames & tail symbols/rules into TempRecycleBin (on top).
    if(h.had_created_slice){
        RecycleRecord created;
        created.kind = RecycleKind::CreatedSlice;
        created.prev_stack_size = h.pre_stack.size();
        for(size_t i = h.pre_stack.size(); i < env_stack.size(); ++i)
            created.extra_frames.push_back(snapshot_env_meta(env_stack[i]));
        created.slice = capture_slice(h.pre_sym_sz, h.pre_rule_sz);
        temp_bin.push(std::move(created));

        while(env_stack.size() > h.pre_stack.size()) env_stack.pop_back();
        rollback_to_sizes(h.pre_sym_sz, h.pre_rule_sz);
    }

    // 3. Synchronize exact pre-command stack frame metadata across all frames.
    if(env_stack.size() != h.pre_stack.size())
        throw runtime_error("Environment stack depth mismatch after undo");
    for(size_t i=0; i<env_stack.size(); ++i) apply_env_meta(env_stack[i], h.pre_stack[i]);
    --cursor;
}

void redo_next_command(ve& env_stack, vector<HistoryRecord>& history, size_t& cursor,
                       PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin){
    if(cursor >= history.size()) throw runtime_error("Nothing to redo");
    const HistoryRecord& h = history[cursor];

    // 1. Restore any created slice / pushed frames popped off during undo (sitting on top of TempRecycleBin).
    if(h.had_created_slice){
        RecycleRecord created = temp_bin.pop();
        if(created.kind != RecycleKind::CreatedSlice)
            throw runtime_error("Expected CreatedSlice on temporary recycle bin during redo");
        restore_slice(created.slice);
        for(const auto& fm:created.extra_frames){
            environment env;
            apply_env_meta(env, fm);
            env_stack.push_back(std::move(env));
        }
    }

    // 2. Re-apply destroyed transitions onto PermanentRecycleBin.
    if(h.post_stack.size() < env_stack.size()){
        // Re-pop frames top-down onto PermanentRecycleBin in exact forward order.
        vector<RecycleRecord> destroyed;
        while(env_stack.size() > h.post_stack.size())
            pop_active_env_recorded(env_stack, &destroyed);
        for(auto& rec:destroyed) perm_bin.push_top(std::move(rec));
    }else if(h.perm_pushed > 0){
        vector<RecycleRecord> mirrors;
        mirrors.reserve(h.perm_pushed);
        for(size_t i=0; i<h.perm_pushed; ++i) mirrors.push_back(temp_bin.pop());
        std::reverse(mirrors.begin(), mirrors.end());
        for(auto& m:mirrors){
            if(m.kind == RecycleKind::ReplacedAst){
                RecycleRecord perm;
                perm.kind = RecycleKind::ReplacedAst;
                perm.sym_id = m.sym_id;
                if(auto it = ast_table.find(m.sym_id); it != ast_table.end() && it->second)
                    perm.ast = std::move(it->second);
                perm_bin.push_top(std::move(perm));
                if(m.ast){
                    ast_table[m.sym_id] = std::move(m.ast);
                    compute_var_summary(m.sym_id);
                }
            }else if(m.kind == RecycleKind::ErasedProven){
                for(size_t fi:m.frame_indices){
                    if(fi < env_stack.size()) env_stack[fi].proven.erase(m.sym_id);
                }
                perm_bin.push_top(std::move(m));
            }else if(m.kind == RecycleKind::PriorityBatch){
                apply_priority_sequence(m.prios, true);
                perm_bin.push_top(std::move(m));
            }else if(m.kind == RecycleKind::DeletedObject){
                if(m.del_proven_sym != static_cast<size_t>(-1)){
                    for(size_t fi:m.del_proven_frames){
                        if(fi < env_stack.size()) env_stack[fi].proven.erase(m.del_proven_sym);
                    }
                }
                for(const auto& se:m.del_symbols){
                    size_t sid = se.sym_id;
                    if(sid < symbol_table.size()){
                        if(sid >= 6) symbol_map.erase(se.name);
                        symbol_to_rule.erase(sid);
                        cr_patterns.erase(sid);
                        raw_macro_defs.erase(sid);
                        long_names.erase(sid);
                        ast_table.erase(sid);
                        var_table.erase(sid);
                        symbol_table[sid].name.clear();
                    }
                }
                for(const auto& re:m.del_rules){
                    size_t rid = re.rule_id;
                    if(rid < rule_table.size() && rule_table[rid] != rule_map.end()){
                        rule_map.erase(rule_table[rid]);
                        rule_table[rid] = rule_map.end();
                    }
                    rule_slot_placeholders.erase(rid);
                    rule_to_symbol.erase(rid);
                }
                perm_bin.push_top(std::move(m));
            }
        }
    }

    // 3. Synchronize exact post-command stack frame metadata across all frames.
    if(env_stack.size() != h.post_stack.size())
        throw runtime_error("Environment stack depth mismatch after redo");
    for(size_t i=0; i<env_stack.size(); ++i) apply_env_meta(env_stack[i], h.post_stack[i]);
    ++cursor;
}
