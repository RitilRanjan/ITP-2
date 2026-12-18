#include "Environment.h"
#include <cctype>

FormalTheory current_theory = FormalTheory::ZFC;

string theory_to_string(FormalTheory t){
    if(t == FormalTheory::FOL) return "FOL";
    if(t == FormalTheory::ZFC) return "ZFC";
    if(t == FormalTheory::PA) return "PA";
    return "UNKNOWN";
}

FormalTheory parse_theory(const string& s){
    string low;
    low.reserve(s.size());
    for(char c:s) low.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    if(low == "fol" || low == "1") return FormalTheory::FOL;
    if(low == "zfc" || low == "2") return FormalTheory::ZFC;
    if(low == "pa"  || low == "3") return FormalTheory::PA;
    throw runtime_error("Unknown formal theory: " + s);
}

size_t add_rule(size_t lhs, const vs_t& rhs, float priority){
    production_rule pr(lhs, rhs, priority);
    auto [it, inserted] = rule_map.insert({pr, rule_table.size()});
    if(!inserted) throw runtime_error("duplicate production rule with same LHS, RHS, and priority");
    rule_table.push_back(it);
    return it->second;
}

void initialise_production_rules(const string& second, const string& LHS){
    size_t lhs_id = pre_defined_map.at(LHS);
    vector<vs_t> alternatives;
    vs_t curr_rhs;
    string curr_tok;

    auto flush_token = [&](){
        if(curr_tok.empty()) return;
        auto it = pre_defined_map.find(curr_tok);
        if(it == pre_defined_map.end()) it = symbol_map.find(curr_tok);
        if(it == symbol_map.end()) throw runtime_error("unknown symbol in pre_defined rule: " + curr_tok);
        curr_rhs.push_back(it->second);
        curr_tok.clear();
    };

    for(char c:second){
        if(c == ' ') flush_token();
        else if(c == '|'){
            flush_token();
            alternatives.push_back(std::move(curr_rhs));
            curr_rhs.clear();
        }else curr_tok += c;
    }
    flush_token();
    if(!curr_rhs.empty()) alternatives.push_back(std::move(curr_rhs));

    for(const auto& rhs:alternatives) add_rule(lhs_id, rhs, 0.0f);
}

void precompute(FormalTheory theory){
    current_theory = theory;
    vs pre_defined = {"P", "T", "U", "V", "F", "PF"};
    for(auto& str:pre_defined){
        pre_defined_map[str] = symbol_table.size();
        symbol_table.emplace_back(str, stype::on);
    }

    vs terminals = {"(", ")", "ε", "ι", "¬", "∧", "∨", "⇒", "⇔", "∀", "∃", "⊥", "⊤", "="};
    if(theory == FormalTheory::ZFC) terminals.push_back("∈");
    else if(theory == FormalTheory::PA) terminals.push_back("S");
    for(auto& str:terminals){
        symbol_map[str] = symbol_table.size();
        symbol_table.emplace_back(str, stype::ot);
    }
    if(theory == FormalTheory::PA){
        symbol_map["0"] = symbol_table.size();
        symbol_table.emplace_back("0", stype::c);
    }

    vpss pre_defined_production_rules = {
        {"P", "T | F | PF"},
        {"T", "V | U | ( T ) | ε V F | ι V F"},
        {"F", "¬ F | F ∨ F | F ∧ F | F ⇒ F | F ⇔ F | ( F ) | ∀ V F | ∃ V F | ⊤ | ⊥ | T = T"},
        {"PF", "( PF ) | PF ∧ PF | PF ∨ PF | PF ⇒ PF | PF ⇔ PF | ¬ PF | ⊤ | ⊥"},
    };
    if(theory == FormalTheory::ZFC){
        pre_defined_production_rules.push_back({"F", "T ∈ T"});
    }else if(theory == FormalTheory::PA){
        pre_defined_production_rules.push_back({"T", "0 | S T"});
    }
    for(auto& pstr:pre_defined_production_rules) initialise_production_rules(pstr.second, pstr.first);
}

static constexpr size_t INVALID_ENV_SYM = static_cast<size_t>(-1);

void init_root_env(ve& stack){
    stack.clear();
    environment root;
    root.symbol_start = symbol_table.size();
    root.rule_start = rule_table.size();
    root.target = INVALID_ENV_SYM;
    root.parent_prove = INVALID_ENV_SYM;
    stack.push_back(std::move(root));
}

bool is_proven_anywhere(const ve& stack, size_t sym_id){
    for(auto it = stack.rbegin(); it != stack.rend(); ++it){
        if(it->proven.count(sym_id)) return true;
    }
    return false;
}

void push_mission_env(ve& stack, size_t target_id, size_t parent_prove_id){
    environment frame;
    frame.symbol_start = symbol_table.size();
    frame.rule_start = rule_table.size();
    frame.target = target_id;
    frame.parent_prove = parent_prove_id;
    stack.push_back(std::move(frame));
}

void rollback_to_sizes(size_t sym_start, size_t rule_start){
    while(rule_table.size() > rule_start){
        size_t rid = rule_table.size() - 1;
        rule_slot_placeholders.erase(rid);
        rule_to_symbol.erase(rid);
        if(rule_table.back() != rule_map.end()) rule_map.erase(rule_table.back());
        rule_table.pop_back();
    }
    while(symbol_table.size() > sym_start){
        size_t sid = symbol_table.size() - 1;
        symbol_to_rule.erase(sid);
        cr_patterns.erase(sid);
        ast_table.erase(sid);
        raw_macro_defs.erase(sid);
        long_names.erase(sid);
        var_table.erase(sid);
        if(!symbol_table.back().name.empty()) symbol_map.erase(symbol_table.back().name);
        symbol_table.pop_back();
    }
}

void pop_active_env(ve& stack){
    if(stack.size() <= 1) throw runtime_error("Cannot pop bottommost root environment");
    environment top = std::move(stack.back());
    stack.pop_back();
    rollback_to_sizes(top.symbol_start, top.rule_start);
}

size_t mark_proven_and_cascade(ve& stack, size_t sym_id){
    if(stack.empty()) throw runtime_error("Environment stack is empty");
    stack.back().proven.insert(sym_id);
    size_t popped = 0;
    while(stack.size() > 1 && stack.back().target != INVALID_ENV_SYM &&
          stack.back().proven.count(stack.back().target)){
        size_t to_prove = stack.back().parent_prove;
        pop_active_env(stack);
        ++popped;
        if(to_prove != INVALID_ENV_SYM) stack.back().proven.insert(to_prove);
    }
    return popped;
}

static bool ast_references_symbol(const node* n, size_t target_id){
    if(!n) return false;
    if(const auto* lf = dynamic_cast<const leaf*>(n)) return lf->symbol_id == target_id;
    const auto* in = dynamic_cast<const Internal*>(n);
    auto rit = rule_to_symbol.find(in->rule_id);
    if(rit != rule_to_symbol.end() && rit->second == target_id) return true;
    for(const auto& ch:in->children) if(ast_references_symbol(ch.get(), target_id)) return true;
    return false;
}

bool has_dependents_after(size_t sym_id){
    for(size_t i = sym_id + 1; i < symbol_table.size(); ++i){
        if(symbol_table[i].name.empty()) continue;
        auto ait = ast_table.find(i);
        if(ait != ast_table.end() && ast_references_symbol(ait->second.get(), sym_id)) return true;
        auto rit = raw_macro_defs.find(i);
        if(rit != raw_macro_defs.end()){
            for(const auto& p:rit->second) if(p.second == sym_id) return true;
        }
    }
    return false;
}

void unprove_everywhere(ve& stack, size_t sym_id){
    for(auto& env:stack) env.proven.erase(sym_id);
}

void update_rule_priority(size_t rule_id, float new_prio){
    if(rule_id >= rule_table.size() || rule_table[rule_id] == rule_map.end())
        throw runtime_error("Invalid rule_id in update_rule_priority");
    production_rule pr = rule_table[rule_id]->first;
    pr.priority = new_prio;
    if(rule_map.count(pr)) throw runtime_error("Priority clash with existing duplicate rule");
    rule_map.erase(rule_table[rule_id]);
    auto [new_it, inserted] = rule_map.insert({pr, rule_id});
    if(!inserted) throw runtime_error("Failed to reinsert rule with updated priority");
    rule_table[rule_id] = new_it;
}

static void count_ast_deps_rec(const node* n, size_t owner_sid,
                               const vector<unordered_set<size_t>>& sym_rules,
                               vector<size_t>& sym_dep, vector<size_t>& rule_dep){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(lf->symbol_id < sym_dep.size() && lf->symbol_id != owner_sid)
            ++sym_dep[lf->symbol_id];
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    if(in->rule_id < rule_dep.size() && !sym_rules[owner_sid].count(in->rule_id))
        ++rule_dep[in->rule_id];
    for(const auto& ch:in->children)
        count_ast_deps_rec(ch.get(), owner_sid, sym_rules, sym_dep, rule_dep);
}

DependencyInfo compute_dependency_info(){
    DependencyInfo info;
    size_t ns = symbol_table.size();
    size_t nr = rule_table.size();
    info.sym_dep.assign(ns, 0);
    info.rule_dep.assign(nr, 0);
    info.sym_rules.resize(ns);

    for(size_t sid = 0; sid < ns; ++sid){
        if(symbol_table[sid].name.empty()) continue;
        if(auto srit = symbol_to_rule.find(sid); srit != symbol_to_rule.end() && srit->second < nr){
            if(rule_table[srit->second] != rule_map.end())
                info.sym_rules[sid].insert(srit->second);
        }
    }
    for(size_t rid = 0; rid < nr; ++rid){
        if(rule_table[rid] == rule_map.end()) continue;
        const production_rule& pr = rule_table[rid]->first;
        if(pr.LHS < ns && !symbol_table[pr.LHS].name.empty() && symbol_table[pr.LHS].type == stype::R)
            info.sym_rules[pr.LHS].insert(rid);
        for(size_t s:pr.RHS){
            if(s < ns && !symbol_table[s].name.empty()) info.sym_rules[s].insert(rid);
        }
    }

    for(size_t owner = 0; owner < ns; ++owner){
        if(symbol_table[owner].name.empty()) continue;
        if(auto ait = ast_table.find(owner); ait != ast_table.end() && ait->second)
            count_ast_deps_rec(ait->second.get(), owner, info.sym_rules, info.sym_dep, info.rule_dep);
        if(auto rmit = raw_macro_defs.find(owner); rmit != raw_macro_defs.end()){
            for(const auto& p:rmit->second){
                if(p.second < ns && p.second != owner) ++info.sym_dep[p.second];
            }
        }
        if(auto crit = cr_patterns.find(owner); crit != cr_patterns.end()){
            for(const auto& p:crit->second){
                if(p.second < ns && p.second != owner) ++info.sym_dep[p.second];
            }
        }
    }

    for(const auto& [rid, slots]:rule_slot_placeholders){
        if(rid >= nr || rule_table[rid] == rule_map.end()) continue;
        for(size_t ph:slots){
            if(ph < ns && !info.sym_rules[ph].count(rid))
                ++info.sym_dep[ph];
        }
    }
    return info;
}

static void remap_ast_rec(node* n, const vector<size_t>& sym_remap, const vector<size_t>& rule_remap){
    if(!n) return;
    if(n->origin_placeholder != INVALID_ENV_SYM && n->origin_placeholder < sym_remap.size())
        n->origin_placeholder = sym_remap[n->origin_placeholder];
    if(auto* lf = dynamic_cast<leaf*>(n)){
        if(lf->symbol_id < sym_remap.size()) lf->symbol_id = sym_remap[lf->symbol_id];
        return;
    }
    auto* in = dynamic_cast<Internal*>(n);
    if(in->rule_id < rule_remap.size()) in->rule_id = rule_remap[in->rule_id];
    for(auto& ch:in->children) remap_ast_rec(ch.get(), sym_remap, rule_remap);
}

void compact_tables_reorganise(ve& stack){
    size_t old_ns = symbol_table.size();
    size_t old_nr = rule_table.size();
    vector<size_t> sym_remap(old_ns, INVALID_ENV_SYM);
    vector<size_t> rule_remap(old_nr, INVALID_ENV_SYM);

    vS new_syms;
    new_syms.reserve(old_ns);
    for(size_t sid = 0; sid < old_ns; ++sid){
        if(symbol_table[sid].name.empty()) continue;
        sym_remap[sid] = new_syms.size();
        new_syms.push_back(std::move(symbol_table[sid]));
    }

    // Snapshot surviving rules before clearing rule_map
    struct LiveRule{
        size_t old_rid;
        production_rule pr;
    };
    vector<LiveRule> live_rules;
    live_rules.reserve(old_nr);
    for(size_t rid = 0; rid < old_nr; ++rid){
        if(rule_table[rid] == rule_map.end()) continue;
        production_rule pr = rule_table[rid]->first;
        pr.LHS = sym_remap[pr.LHS];
        for(size_t& s:pr.RHS) s = sym_remap[s];
        rule_remap[rid] = live_rules.size();
        live_rules.push_back(LiveRule{rid, std::move(pr)});
    }

    // Update symbol_start / rule_start using prefix count of surviving entries before each boundary
    auto count_sym_before = [&](size_t old_idx){
        size_t c = 0;
        size_t lim = std::min(old_idx, old_ns);
        for(size_t i=0; i<lim; ++i) if(sym_remap[i] != INVALID_ENV_SYM) ++c;
        return c;
    };
    auto count_rule_before = [&](size_t old_idx){
        size_t c = 0;
        size_t lim = std::min(old_idx, old_nr);
        for(size_t i=0; i<lim; ++i) if(rule_remap[i] != INVALID_ENV_SYM) ++c;
        return c;
    };
    for(auto& env:stack){
        env.symbol_start = count_sym_before(env.symbol_start);
        env.rule_start = count_rule_before(env.rule_start);
        if(env.target != INVALID_ENV_SYM && env.target < old_ns) env.target = sym_remap[env.target];
        if(env.parent_prove != INVALID_ENV_SYM && env.parent_prove < old_ns) env.parent_prove = sym_remap[env.parent_prove];
        u_ss_t np;
        for(size_t p:env.proven) if(p < old_ns && sym_remap[p] != INVALID_ENV_SYM) np.insert(sym_remap[p]);
        env.proven = std::move(np);
        u_ss_t na;
        for(size_t a:env.assumed_vars) if(a < old_ns && sym_remap[a] != INVALID_ENV_SYM) na.insert(sym_remap[a]);
        env.assumed_vars = std::move(na);
    }

    // Rebuild symbol_table, symbol_map, pre_defined_map
    symbol_table = std::move(new_syms);
    symbol_map.clear();
    for(size_t sid = 0; sid < symbol_table.size(); ++sid){
        if(symbol_table[sid].type != stype::on)
            symbol_map[symbol_table[sid].name] = sid;
    }
    for(auto& [pname, pid]:pre_defined_map){
        if(pid < old_ns) pid = sym_remap[pid];
    }

    // Rebuild rule_map and rule_table
    rule_map.clear();
    rule_table.clear();
    rule_table.reserve(live_rules.size());
    for(size_t new_rid = 0; new_rid < live_rules.size(); ++new_rid){
        auto [it, inserted] = rule_map.insert({live_rules[new_rid].pr, new_rid});
        (void)inserted;
        rule_table.push_back(it);
    }

    // Remap auxiliary maps
    unordered_map<size_t, size_t> new_s2r;
    for(const auto& [os, orid]:symbol_to_rule){
        if(os < old_ns && sym_remap[os] != INVALID_ENV_SYM && orid < old_nr && rule_remap[orid] != INVALID_ENV_SYM)
            new_s2r[sym_remap[os]] = rule_remap[orid];
    }
    symbol_to_rule = std::move(new_s2r);

    unordered_map<size_t, size_t> new_r2s;
    for(const auto& [orid, os]:rule_to_symbol){
        if(orid < old_nr && rule_remap[orid] != INVALID_ENV_SYM && os < old_ns && sym_remap[os] != INVALID_ENV_SYM)
            new_r2s[rule_remap[orid]] = sym_remap[os];
    }
    rule_to_symbol = std::move(new_r2s);

    unordered_map<size_t, vs_t> new_slots;
    for(const auto& [orid, sl]:rule_slot_placeholders){
        if(orid >= old_nr || rule_remap[orid] == INVALID_ENV_SYM) continue;
        vs_t nsl;
        nsl.reserve(sl.size());
        for(size_t ph:sl) nsl.push_back((ph < old_ns) ? sym_remap[ph] : INVALID_ENV_SYM);
        new_slots[rule_remap[orid]] = std::move(nsl);
    }
    rule_slot_placeholders = std::move(new_slots);

    unordered_map<size_t, vector<pair<size_t, size_t>>> new_cr;
    for(const auto& [os, pat]:cr_patterns){
        if(os >= old_ns || sym_remap[os] == INVALID_ENV_SYM) continue;
        vector<pair<size_t, size_t>> np;
        for(const auto& p:pat) np.emplace_back(p.first, sym_remap[p.second]);
        new_cr[sym_remap[os]] = std::move(np);
    }
    cr_patterns = std::move(new_cr);

    unordered_map<size_t, vector<pair<size_t, size_t>>> new_raw;
    for(const auto& [os, toks]:raw_macro_defs){
        if(os >= old_ns || sym_remap[os] == INVALID_ENV_SYM) continue;
        vector<pair<size_t, size_t>> nt;
        for(const auto& p:toks) nt.emplace_back(p.first, sym_remap[p.second]);
        new_raw[sym_remap[os]] = std::move(nt);
    }
    raw_macro_defs = std::move(new_raw);

    unordered_map<size_t, vs> new_ln;
    for(auto& [os, ln]:long_names){
        if(os < old_ns && sym_remap[os] != INVALID_ENV_SYM) new_ln[sym_remap[os]] = std::move(ln);
    }
    long_names = std::move(new_ln);

    unordered_map<size_t, u_pn> new_ast;
    for(auto& [os, ast]:ast_table){
        if(os < old_ns && sym_remap[os] != INVALID_ENV_SYM && ast){
            remap_ast_rec(ast.get(), sym_remap, rule_remap);
            new_ast[sym_remap[os]] = std::move(ast);
        }
    }
    ast_table = std::move(new_ast);

    unordered_map<size_t, var_summary> new_vt;
    for(const auto& [os, vs]:var_table){
        if(os >= old_ns || sym_remap[os] == INVALID_ENV_SYM) continue;
        var_summary nvs;
        for(size_t v:vs.explicit_free) if(v < old_ns && sym_remap[v] != INVALID_ENV_SYM) nvs.explicit_free.insert(sym_remap[v]);
        for(size_t v:vs.explicit_bound) if(v < old_ns && sym_remap[v] != INVALID_ENV_SYM) nvs.explicit_bound.insert(sym_remap[v]);
        for(size_t v:vs.implicit_free) if(v < old_ns && sym_remap[v] != INVALID_ENV_SYM) nvs.implicit_free.insert(sym_remap[v]);
        for(size_t v:vs.implicit_bound) if(v < old_ns && sym_remap[v] != INVALID_ENV_SYM) nvs.implicit_bound.insert(sym_remap[v]);
        new_vt[sym_remap[os]] = std::move(nvs);
    }
    var_table = std::move(new_vt);
}
