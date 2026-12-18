#include "DefinitionExpander.h"
#include <algorithm>
#include <cfloat>

static constexpr size_t INVALID_SYM = static_cast<size_t>(-1);

static inline bool is_var_kind(stype t){
    return t == stype::nv || t == stype::av;
}

static inline bool is_reg_ph_kind(stype t){
    return t == stype::pv || t == stype::pu || t == stype::pt || t == stype::pf;
}

static inline bool is_dist_ph_kind(stype t){
    return t == stype::dv || t == stype::du || t == stype::dt || t == stype::df;
}

static inline bool is_rep_kind(stype t){
    return t == stype::R;
}

static stype distinct_to_regular(stype t){
    switch(t){
        case stype::dv: return stype::pv;
        case stype::du: return stype::pu;
        case stype::dt: return stype::pt;
        case stype::df: return stype::pf;
        default: throw runtime_error("Expected distinct placeholder type");
    }
}

static string regular_lhs_name(stype t){
    switch(t){
        case stype::pv: case stype::dv: return "V";
        case stype::pu: case stype::du: return "U";
        case stype::pt: case stype::dt: return "T";
        case stype::pf: case stype::df: return "F";
        default: throw runtime_error("Expected placeholder type");
    }
}

static size_t lookup_sym_or_invalid(const string& name){
    auto it = symbol_map.find(name);
    return it == symbol_map.end() ? INVALID_SYM : it->second;
}

static bool is_binder_op(size_t sym_id){
    return sym_id == lookup_sym_or_invalid("∀") || sym_id == lookup_sym_or_invalid("∃") ||
           sym_id == lookup_sym_or_invalid("ε") || sym_id == lookup_sym_or_invalid("ι");
}

static size_t extract_var_id(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() != 1) return INVALID_SYM;
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    return lf ? lf->symbol_id : INVALID_SYM;
}

static bool is_binder_node(const Internal* in, size_t& out_var){
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || !is_binder_op(op->symbol_id)) return false;
    out_var = extract_var_id(in->children[1].get());
    return out_var != INVALID_SYM;
}

static bool is_bare_var_term(const node* n){
    size_t v = extract_var_id(n);
    return v != INVALID_SYM && is_var_kind(symbol_table[v].type);
}

static size_t get_leading_space(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.empty()) return 0;
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    return lf ? lf->space : 0;
}

static void set_leading_space(node* n, size_t sp){
    while(auto* in = dynamic_cast<Internal*>(n)){
        if(in->children.empty()) return;
        n = in->children[0].get();
    }
    if(auto* lf = dynamic_cast<leaf*>(n)) lf->space = sp;
}

static void push_macro_bound_vars(size_t sym_id, unordered_set<size_t>& macro_bound, vs_t& pushed){
    auto it = var_table.find(sym_id);
    if(it == var_table.end()) return;
    for(size_t v:it->second.explicit_bound) if(macro_bound.insert(v).second) pushed.push_back(v);
    for(size_t v:it->second.implicit_bound) if(macro_bound.insert(v).second) pushed.push_back(v);
}

static void pop_macro_bound_vars(unordered_set<size_t>& macro_bound, const vs_t& pushed){
    for(size_t v:pushed) macro_bound.erase(v);
}

static unordered_set<size_t> collect_free_var_ids(const node* n){
    var_summary vs = analyze_variables(n);
    unordered_set<size_t> out = std::move(vs.explicit_free);
    for(size_t v:vs.implicit_free) out.insert(v);
    return out;
}

static bool ast_contains_var_free(const node* n, size_t var_id){
    return collect_free_var_ids(n).count(var_id) > 0;
}

// ======================= CLI Prompt Handler =======================

string cli_expand_prompt_handler::request_placeholder_input(size_t ph_id){
    std::cout << "Enter replacement (nickname or expression) for placeholder '"
              << symbol_table[ph_id].name << "' (" << regular_lhs_name(symbol_table[ph_id].type) << "): ";
    string line;
    if(!std::getline(std::cin, line)) throw runtime_error("EOF while prompting for placeholder");
    return line;
}

bool cli_expand_prompt_handler::confirm_variable_capture(const string& message){
    std::cout << message << " (yes/no): ";
    string ans;
    if(!std::getline(std::cin, ans)) return false;
    return ans == "yes" || ans == "y" || ans == "Y" || ans == "YES";
}

// ======================= Repetition & Macro Registration =======================

static size_t add_rule_with_slots(size_t lhs, const vs_t& rhs, vs_t slots, float priority){
    size_t rid = add_rule(lhs, rhs, priority);
    rule_slot_placeholders[rid] = std::move(slots);
    return rid;
}

static vs_t make_slot_vector(const vs_t& tokens){
    vs_t slots;
    slots.reserve(tokens.size());
    for(size_t tok:tokens){
        stype t = symbol_table[tok].type;
        if(is_reg_ph_kind(t) || is_dist_ph_kind(t) || is_rep_kind(t)) slots.push_back(tok);
        else slots.push_back(INVALID_SYM);
    }
    return slots;
}

size_t register_repetition(const string& name, const string& pattern, float priority){
    if(symbol_map.count(name) || pre_defined_map.count(name))
        throw runtime_error("Symbol name already exists: " + name);

    auto [pat_sp, pat_toks] = lexer(pattern, symbol_table, true);
    if(pat_toks.empty()) throw runtime_error("Repetition pattern cannot be empty");
    for(size_t tok:pat_toks){
        if(is_rep_kind(symbol_table[tok].type))
            throw runtime_error("Nested repetition placeholder is prohibited: " + symbol_table[tok].name);
    }

    size_t r_id = symbol_table.size();
    symbol_map[name] = r_id;
    symbol_table.emplace_back(name, stype::R);

    add_rule(r_id, {}, priority);// r -> ε
    vs_t rec_rhs = {r_id};
    vs_t pat_rhs = create_production_rule_RHS(pat_toks, true);
    rec_rhs.insert(rec_rhs.end(), pat_rhs.begin(), pat_rhs.end());

    vs_t pat_slots = make_slot_vector(pat_toks);
    vs_t rec_slots = {r_id};
    rec_slots.insert(rec_slots.end(), pat_slots.begin(), pat_slots.end());
    add_rule_with_slots(r_id, rec_rhs, std::move(rec_slots), priority);

    vector<pair<size_t, size_t>> pat_pairs;
    pat_pairs.reserve(pat_toks.size());
    for(size_t i=0; i<pat_toks.size(); ++i) pat_pairs.emplace_back(pat_sp[i], pat_toks[i]);
    cr_patterns[r_id] = std::move(pat_pairs);
    return r_id;
}

// Temporary RAII symbols & rules for unrolling distinct placeholders inside repetition definitions.
struct TempRepBindingsGuard{
    size_t saved_sym_size;
    size_t saved_rule_size;
    unordered_map<size_t, vector<size_t>> dist_to_temp_phs;
    bool active = true;

    TempRepBindingsGuard() : saved_sym_size(symbol_table.size()), saved_rule_size(rule_table.size()){}
    ~TempRepBindingsGuard(){ rollback(); }

    size_t get_or_create_temp(size_t dist_ph_id, size_t rep_idx){
        auto& vec = dist_to_temp_phs[dist_ph_id];
        if(rep_idx < vec.size() && vec[rep_idx] != INVALID_SYM) return vec[rep_idx];
        if(rep_idx >= vec.size()) vec.resize(rep_idx + 1, INVALID_SYM);

        stype reg_kind = distinct_to_regular(symbol_table[dist_ph_id].type);
        string base = "__rep_" + symbol_table[dist_ph_id].name + "_" + std::to_string(rep_idx);
        string tname = base;
        size_t salt = 0;
        while(symbol_map.count(tname)) tname = base + "_" + std::to_string(salt++);

        size_t tid = symbol_table.size();
        symbol_map[tname] = tid;
        symbol_table.emplace_back(tname, reg_kind);

        size_t lhs = pre_defined_map.at(regular_lhs_name(reg_kind));
        add_rule(lhs, {tid}, 0.0f);
        vec[rep_idx] = tid;
        return tid;
    }

    void rollback(){
        if(!active) return;
        active = false;
        while(rule_table.size() > saved_rule_size){
            rule_slot_placeholders.erase(rule_table.size() - 1);
            rule_map.erase(rule_table.back());
            rule_table.pop_back();
        }
        while(symbol_table.size() > saved_sym_size){
            symbol_map.erase(symbol_table.back().name);
            symbol_table.pop_back();
        }
    }
};

static pair<vs_t, vs_t> unroll_raw_definition(const vector<pair<size_t, size_t>>& raw_toks, size_t rep_count, TempRepBindingsGuard& guard){
    vs_t out_sp, out_tok;
    for(size_t i=0; i<raw_toks.size(); ++i){
        size_t sp_i = raw_toks[i].first;
        size_t sym = raw_toks[i].second;
        stype t = symbol_table[sym].type;
        if(is_dist_ph_kind(t))
            throw runtime_error("Distinct placeholder used directly outside repetition pattern: " + symbol_table[sym].name);
        if(is_rep_kind(t)){
            const auto& pat = cr_patterns.at(sym);
            for(size_t r=0; r<rep_count; ++r){
                for(size_t p=0; p<pat.size(); ++p){
                    size_t p_sp = (r == 0 && p == 0) ? sp_i : pat[p].first;
                    size_t p_sym = pat[p].second;
                    if(is_dist_ph_kind(symbol_table[p_sym].type))
                        p_sym = guard.get_or_create_temp(p_sym, r);
                    out_sp.push_back(p_sp);
                    out_tok.push_back(p_sym);
                }
            }
        }else{
            out_sp.push_back(sp_i);
            out_tok.push_back(sym);
        }
    }
    return {std::move(out_sp), std::move(out_tok)};
}

size_t register_macro(const string& nick, const string& lhs_nt, const string& signature,
                      const string& def_str, stype kind, float priority){
    if(symbol_map.count(nick) || pre_defined_map.count(nick))
        throw runtime_error("Nickname already exists: " + nick);

    auto [sig_sp, sig_toks] = lexer(signature, symbol_table, true);
    (void)sig_sp;
    vs_t rhs = create_production_rule_RHS(sig_toks, false);
    size_t lhs_id = pre_defined_map.at(lhs_nt);
    size_t rid = add_rule_with_slots(lhs_id, rhs, make_slot_vector(sig_toks), priority);

    // If lexing signature created a token with the same name as nick (e.g. "one" or "pred" in "pred ( u1 )"),
    // reuse that symbol_id and set its kind so symbol_map[nick] and rule RHS share the exact same ID.
    size_t sym_id = INVALID_SYM;
    for(size_t tok:sig_toks){
        if(symbol_table[tok].name == nick){ sym_id = tok; break; }
    }
    if(sym_id != INVALID_SYM){
        symbol_table[sym_id].type = kind;
    }else{
        sym_id = symbol_table.size();
        symbol_map[nick] = sym_id;
        symbol_table.emplace_back(nick, kind);
    }
    rule_to_symbol[rid] = sym_id;
    symbol_to_rule[sym_id] = rid;

    bool name_has_ph = false;
    bool name_has_rep = false;
    unordered_set<size_t> name_var_phs;
    for(size_t tok:sig_toks){
        stype st = symbol_table[tok].type;
        if(is_reg_ph_kind(st) || is_dist_ph_kind(st) || is_rep_kind(st)) name_has_ph = true;
        if(st == stype::R) name_has_rep = true;
        if(st == stype::pv) name_var_phs.insert(tok);
    }

    stype concrete_kind = kind;
    if(kind != stype::c){
        bool is_fn = is_function_like(kind) || lhs_nt == "U";
        bool empty_def = def_str.empty();
        if(is_fn){
            if(name_has_ph) concrete_kind = empty_def ? stype::fs : stype::fm;
            else concrete_kind = empty_def ? stype::ts : stype::tm;
        }else{
            if(name_has_ph) concrete_kind = empty_def ? stype::rs : stype::rm;
            else concrete_kind = empty_def ? stype::fos : stype::fo;
        }
    }
    symbol_table[sym_id].type = concrete_kind;

    if(def_str.empty()) return sym_id;// FunctionSchema / RelationSchema / TermSchema / FormulaSchema

    auto [def_sp, def_toks] = lexer(def_str, symbol_table, false);
    (void)def_sp;
    bool def_has_rep = false;
    unordered_set<size_t> def_var_phs;
    for(size_t tok:def_toks){
        stype t = symbol_table[tok].type;
        if(is_dist_ph_kind(t))
            throw runtime_error("Distinct placeholder used directly in definition outside cR: " + symbol_table[tok].name);
        if(t == stype::R){
            if(!name_has_rep)
                throw runtime_error("Repetition placeholder in definition requires one in name argument");
            def_has_rep = true;
        }
        if(t == stype::pv) def_var_phs.insert(tok);
    }

    for(size_t pv_id:name_var_phs){
        if(!def_var_phs.count(pv_id))
            throw runtime_error("Variable placeholder in name must also appear in definition: " + symbol_table[pv_id].name);
    }

    size_t start_sym = pre_defined_map.at(lhs_nt == "U" ? "T" : "F");
    if(!def_has_rep){
        ast_table[sym_id] = parse_tokens(def_toks, def_sp, start_sym);
        compute_var_summary(sym_id);
    }else{
        // Do not parse definitions containing repetition placeholders at creation time;
        // store pre-lexed (space, symbol_id) tokens and parse once during expansion.
        vector<pair<size_t, size_t>> lexed_def;
        lexed_def.reserve(def_toks.size());
        for(size_t k=0; k<def_toks.size(); ++k) lexed_def.emplace_back(def_sp[k], def_toks[k]);
        raw_macro_defs[sym_id] = std::move(lexed_def);
    }
    return sym_id;
}

// ======================= Matching by rule_id + origin_placeholder =======================

static bool collect_rep_spine(const node* rep_node, size_t r_lhs, size_t& out_count,
                              unordered_map<size_t, const node*>& std_bindings,
                              unordered_map<size_t, vector<const node*>>& dist_seqs){
    const auto* in = dynamic_cast<const Internal*>(rep_node);
    if(!in || rule_table[in->rule_id]->first.LHS != r_lhs) return false;

    const vs_t& rhs = rule_table[in->rule_id]->first.RHS;
    if(rhs.empty()){
        out_count = 0;
        return true;
    }
    if(in->children.empty()) return false;

    size_t prefix_count = 0;
    if(!collect_rep_spine(in->children[0].get(), r_lhs, prefix_count, std_bindings, dist_seqs)) return false;

    unordered_map<size_t, const node*> instance_distinct;
    for(size_t i=1; i<in->children.size(); ++i){
        const node* ch = in->children[i].get();
        size_t ph = ch->origin_placeholder;
        if(ph == INVALID_SYM) continue;
        stype t = symbol_table[ph].type;
        if((t == stype::pu || t == stype::du) && is_bare_var_term(ch)) return false;

        if(is_reg_ph_kind(t)){
            auto [it, inserted] = std_bindings.emplace(ph, ch);
            if(!inserted && !ast_equals(it->second, ch, false)) return false;
        }else if(is_dist_ph_kind(t)){
            auto [it, inserted] = instance_distinct.emplace(ph, ch);
            if(!inserted && !ast_equals(it->second, ch, false)) return false;
        }
    }

    for(const auto& [dph, dnode]:instance_distinct) dist_seqs[dph].push_back(dnode);
    out_count = prefix_count + 1;
    return true;
}

static bool extract_match_from_node(const node* n, size_t macro_id, expansion_match& out){
    auto srit = symbol_to_rule.find(macro_id);
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(srit != symbol_to_rule.end()) return false;
        if(lf->symbol_id != macro_id) return false;
        out.macro_id = macro_id;
        out.matched_node = n;
        out.repetition_count = 0;
        return true;
    }

    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in) return false;
    if(srit == symbol_to_rule.end()){
        if(in->children.size() == 1){
            if(const auto* ch = dynamic_cast<const leaf*>(in->children[0].get())){
                if(ch->symbol_id == macro_id){
                    out.macro_id = macro_id;
                    out.matched_node = n;
                    out.repetition_count = 0;
                    return true;
                }
            }
        }
        return false;
    }

    if(in->rule_id != srit->second) return false;

    out.macro_id = macro_id;
    out.matched_node = n;
    bool has_rep = false;
    size_t common_rep = 0;

    for(const auto& ch_ptr:in->children){
        const node* ch = ch_ptr.get();
        size_t ph = ch->origin_placeholder;
        if(ph == INVALID_SYM) continue;
        stype t = symbol_table[ph].type;
        if(t == stype::R){
            size_t cnt = 0;
            if(!collect_rep_spine(ch, ph, cnt, out.standard_bindings, out.distinct_sequences)) return false;
            if(!has_rep){ has_rep = true; common_rep = cnt; }
            else if(common_rep != cnt) return false;
        }else if(is_reg_ph_kind(t)){
            if(t == stype::pu && is_bare_var_term(ch)) return false;
            auto [it, inserted] = out.standard_bindings.emplace(ph, ch);
            if(!inserted && !ast_equals(it->second, ch, false)) return false;
        }
    }
    out.repetition_count = has_rep ? common_rep : 0;
    return true;
}

static void find_occ_preorder(const node* cur, size_t macro_id, vs_t& path, vector<expansion_match>& out){
    if(!cur) return;
    expansion_match cand;
    if(extract_match_from_node(cur, macro_id, cand)){
        cand.path = path;
        out.push_back(std::move(cand));
    }
    if(const auto* in = dynamic_cast<const Internal*>(cur)){
        for(size_t i=0; i<in->children.size(); ++i){
            path.push_back(i);
            find_occ_preorder(in->children[i].get(), macro_id, path, out);
            path.pop_back();
        }
    }
}

vector<expansion_match> find_macro_occurrences(const node* target, size_t macro_id){
    vector<expansion_match> out;
    if(!target || macro_id >= symbol_table.size()) return out;
    vs_t path;
    find_occ_preorder(target, macro_id, path, out);
    return out;
}

// ======================= Prompt Resolution & Capture Validation =======================

static u_pn resolve_prompt_input(size_t ph_id, const string& input, vector<pair<size_t, bool>>& created_temp){
    stype pk = symbol_table[ph_id].type;
    vps_ts raw_toks = split(input);
    if(raw_toks.empty()) throw runtime_error("Empty input at placeholder prompt");

    if(raw_toks.size() == 1){
        const string& word = raw_toks[0].second;
        auto it = symbol_map.find(word);
        if(it != symbol_map.end()){
            size_t sid = it->second;
            stype st = symbol_table[sid].type;
            if(pk == stype::pv){
                if(!is_var_kind(st)) throw runtime_error("Expected variable nickname, got: " + word);
                return parse_tokens({sid}, {0}, pre_defined_map.at("V"));
            }
            return parse_tokens({sid}, {0}, pre_defined_map.at(regular_lhs_name(pk)));
        }

        // Brand-new nickname entered at prompt (Idea A): create symbol + production rule cleanly.
        size_t new_id = symbol_table.size();
        stype new_kind = (pk == stype::pv) ? stype::nv : ((pk == stype::pf) ? stype::fos : stype::ts);
        size_t lhs_id = pre_defined_map.at(pk == stype::pv ? "V" : (pk == stype::pf ? "F" : "U"));
        symbol_map[word] = new_id;
        symbol_table.emplace_back(word, new_kind);
        add_rule(lhs_id, {new_id}, 0.0f);
        created_temp.emplace_back(new_id, true);
        return parse_tokens({new_id}, {0}, pre_defined_map.at(regular_lhs_name(pk)));
    }

    if(pk == stype::pv) throw runtime_error("Expected single variable nickname, got multi-token input");
    return parse_definition(input, pre_defined_map.at(regular_lhs_name(pk)));
}

static void collect_unbound_phs_rec(const node* n, const unordered_map<size_t, u_pn>& bound, vs_t& out,
                                    unordered_set<size_t>& seen){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(is_reg_ph_kind(symbol_table[lf->symbol_id].type) && !bound.count(lf->symbol_id)){
            if(seen.insert(lf->symbol_id).second) out.push_back(lf->symbol_id);
        }
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    for(const auto& ch:in->children) collect_unbound_phs_rec(ch.get(), bound, out, seen);
}

static void check_def_capture_rec(const node* n, const unordered_map<size_t, u_pn>& bindings,
                                  const unordered_set<size_t>& enclosing_binders,
                                  unordered_map<size_t, size_t>& def_binders,
                                  unordered_set<size_t>& def_macro_bound,
                                  const unordered_set<size_t>& newly_prompted_vars,
                                  const unordered_set<const node*>& spliced_arg_roots,
                                  bool& any_capture, bool& prompt_capture){
    if(!n) return;
    if(spliced_arg_roots.count(n)){
        unordered_set<size_t> arg_free = collect_free_var_ids(n);
        for(size_t fv:arg_free){
            if(def_binders.count(fv) || def_macro_bound.count(fv)){
                any_capture = true;
                if(newly_prompted_vars.count(fv)) prompt_capture = true;
            }
        }
        return;
    }
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        size_t sid = lf->symbol_id;
        if(is_reg_ph_kind(symbol_table[sid].type)){
            auto bit = bindings.find(sid);
            if(bit == bindings.end()) return;
            if(symbol_table[sid].type == stype::pv){
                size_t pv = extract_var_id(bit->second.get());
                if(pv != INVALID_SYM && !def_binders.count(sid) && !def_binders.count(pv) && enclosing_binders.count(pv)){
                    any_capture = true;
                    if(newly_prompted_vars.count(pv)) prompt_capture = true;
                }
            }else{
                unordered_set<size_t> arg_free = collect_free_var_ids(bit->second.get());
                for(size_t fv:arg_free){
                    if(def_binders.count(fv) || def_macro_bound.count(fv)){
                        any_capture = true;
                        if(newly_prompted_vars.count(fv)) prompt_capture = true;
                    }
                    if(enclosing_binders.count(fv) && newly_prompted_vars.count(sid)){
                        any_capture = true;
                        prompt_capture = true;
                    }
                }
            }
            return;
        }
        if(is_var_kind(symbol_table[sid].type)){
            if(!def_binders.count(sid) && enclosing_binders.count(sid)) any_capture = true;
            return;
        }
        auto vit = var_table.find(sid);
        if(vit != var_table.end()){
            for(size_t fv:vit->second.explicit_free) if(!def_binders.count(fv) && enclosing_binders.count(fv)) any_capture = true;
            for(size_t fv:vit->second.implicit_free) if(!def_binders.count(fv) && enclosing_binders.count(fv)) any_capture = true;
        }
        return;
    }

    const auto* in = dynamic_cast<const Internal*>(n);
    size_t bv = INVALID_SYM;
    if(is_binder_node(in, bv)){
        bool was_prompted_binder = false;
        if(symbol_table[bv].type == stype::pv){
            auto bit = bindings.find(bv);
            if(bit != bindings.end()){
                bv = extract_var_id(bit->second.get());
                was_prompted_binder = newly_prompted_vars.count(bv) > 0;
            }
        }
        if(bv != INVALID_SYM && is_var_kind(symbol_table[bv].type)){
            if(was_prompted_binder && !def_binders.count(bv) && ast_contains_var_free(in->children[2].get(), bv)){
                any_capture = true;
                prompt_capture = true;
            }
            ++def_binders[bv];
            check_def_capture_rec(in->children[2].get(), bindings, enclosing_binders, def_binders, def_macro_bound,
                                  newly_prompted_vars, spliced_arg_roots, any_capture, prompt_capture);
            if(--def_binders[bv] == 0) def_binders.erase(bv);
            return;
        }
    }

    vs_t pushed;
    auto rit = rule_to_symbol.find(in->rule_id);
    if(rit != rule_to_symbol.end()) push_macro_bound_vars(rit->second, def_macro_bound, pushed);
    for(const auto& ch:in->children){
        check_def_capture_rec(ch.get(), bindings, enclosing_binders, def_binders, def_macro_bound,
                              newly_prompted_vars, spliced_arg_roots, any_capture, prompt_capture);
    }
    pop_macro_bound_vars(def_macro_bound, pushed);
}

static size_t find_single_placeholder_leaf(const Internal* in){
    if(in->children.size() != 1) return INVALID_SYM;
    const auto* lf = dynamic_cast<const leaf*>(in->children[0].get());
    if(!lf) return INVALID_SYM;
    if(is_reg_ph_kind(symbol_table[lf->symbol_id].type)) return lf->symbol_id;
    return INVALID_SYM;
}

static u_pn instantiate_def_ast_rec(const node* n, const unordered_map<size_t, u_pn>& bindings,
                                      unordered_set<const node*>* spliced_roots = nullptr){
    if(!n) return nullptr;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        auto bit = bindings.find(lf->symbol_id);
        if(bit != bindings.end()){
            u_pn rep = copy_ast(bit->second.get());
            set_leading_space(rep.get(), lf->space);
            rep->origin_placeholder = lf->origin_placeholder;
            if(spliced_roots) spliced_roots->insert(rep.get());
            return rep;
        }
        return copy_ast(lf);
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    size_t single_ph = find_single_placeholder_leaf(in);
    if(single_ph != INVALID_SYM){
        auto bit = bindings.find(single_ph);
        if(bit != bindings.end()){
            u_pn rep = copy_ast(bit->second.get());
            set_leading_space(rep.get(), get_leading_space(in));
            rep->origin_placeholder = in->origin_placeholder;
            if(spliced_roots) spliced_roots->insert(rep.get());
            return rep;
        }
    }
    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    res->children.reserve(in->children.size());
    for(const auto& ch:in->children) res->children.push_back(instantiate_def_ast_rec(ch.get(), bindings, spliced_roots));
    return res;
}

static void collect_enclosing_binders_at_path(const node* cur, const vs_t& path, size_t idx,
                                              unordered_set<size_t>& enclosing){
    if(!cur || idx >= path.size()) return;
    const auto* in = dynamic_cast<const Internal*>(cur);
    if(!in) return;
    size_t child_i = path[idx];
    if(child_i >= in->children.size()) return;

    size_t bv = INVALID_SYM;
    if(is_binder_node(in, bv) && child_i == 2 && is_var_kind(symbol_table[bv].type))
        enclosing.insert(bv);

    auto rit = rule_to_symbol.find(in->rule_id);
    if(rit != rule_to_symbol.end()){
        auto vit = var_table.find(rit->second);
        if(vit != var_table.end()){
            for(size_t v:vit->second.explicit_bound) enclosing.insert(v);
            for(size_t v:vit->second.implicit_bound) enclosing.insert(v);
        }
    }
    collect_enclosing_binders_at_path(in->children[child_i].get(), path, idx + 1, enclosing);
}

static bool is_t_wrapper_to_u(const node* n){
    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in || in->children.size() != 1) return false;
    auto tit = pre_defined_map.find("T"), uit = pre_defined_map.find("U");
    if(tit == pre_defined_map.end() || uit == pre_defined_map.end()) return false;
    const auto& pr = rule_table[in->rule_id]->first;
    return pr.LHS == tit->second && pr.RHS.size() == 1 && pr.RHS[0] == uit->second;
}

static size_t get_lhs_id(const node* n){
    const auto* in = dynamic_cast<const Internal*>(n);
    return in ? rule_table[in->rule_id]->first.LHS : INVALID_SYM;
}

static u_pn coalesce_term_node(u_pn inner, size_t expected_lhs){
    if(expected_lhs == pre_defined_map["U"] && is_t_wrapper_to_u(inner.get())){
        auto* tin = dynamic_cast<Internal*>(inner.get());
        size_t op_ph = tin->origin_placeholder;
        size_t sp = get_leading_space(tin);
        u_pn child = std::move(tin->children[0]);
        child->origin_placeholder = op_ph;
        set_leading_space(child.get(), sp);
        return child;
    }
    return inner;
}

static u_pn expand_match_subtree(const expansion_match& match, const unordered_set<size_t>& enclosing_binders,
                                 expand_prompt_handler* prompt, bool& out_capture){
    size_t macro_id = match.macro_id;
    auto raw_it = raw_macro_defs.find(macro_id);
    auto ast_it = ast_table.find(macro_id);
    if(raw_it == raw_macro_defs.end() && (ast_it == ast_table.end() || !ast_it->second))
        throw runtime_error("Cannot expand schema without definition: " + symbol_table[macro_id].name);

    unordered_map<size_t, u_pn> bindings;
    for(const auto& [ph, sub]:match.standard_bindings) bindings[ph] = copy_ast(sub);

    u_pn parsed_raw_def;
    const node* def_root = nullptr;
    unordered_set<const node*> spliced_arg_roots;

    if(raw_it != raw_macro_defs.end()){
        TempRepBindingsGuard rep_guard;
        auto srit = symbol_to_rule.find(macro_id);
        string nt = (srit != symbol_to_rule.end() &&
                     rule_table[srit->second]->first.LHS == pre_defined_map.at("U")) ? "T" : "F";
        auto [unrolled_sp, unrolled_tok] = unroll_raw_definition(raw_it->second, match.repetition_count, rep_guard);
        try{
            parsed_raw_def = parse_tokens(unrolled_tok, unrolled_sp, pre_defined_map.at(nt));
        }catch(const std::exception&){
            throw runtime_error("parsing of expanded term/formula failed");
        }

        unordered_map<size_t, u_pn> rep_bindings;
        for(const auto& [dph, temp_vec]:rep_guard.dist_to_temp_phs){
            auto seq_it = match.distinct_sequences.find(dph);
            for(size_t i=0; i<temp_vec.size(); ++i){
                if(temp_vec[i] == INVALID_SYM) continue;
                if(seq_it == match.distinct_sequences.end() || i >= seq_it->second.size())
                    throw runtime_error("Distinct placeholder not bound by name argument: " + symbol_table[dph].name);
                rep_bindings[temp_vec[i]] = copy_ast(seq_it->second[i]);
            }
        }
        parsed_raw_def = instantiate_def_ast_rec(parsed_raw_def.get(), rep_bindings, &spliced_arg_roots);
        rep_guard.rollback();// Clean up __rep_* before prompting may permanently add new user symbols.
        def_root = parsed_raw_def.get();
    }else{
        def_root = ast_it->second.get();
        auto pit = pre_defined_map.find("P");
        if(pit != pre_defined_map.end()){
            while(const auto* pin = dynamic_cast<const Internal*>(def_root)){
                if(pin->children.size() == 1 && rule_table[pin->rule_id]->first.LHS == pit->second)
                    def_root = pin->children[0].get();
                else break;
            }
        }
    }

    vs_t unbound_phs;
    unordered_set<size_t> seen_unbound;
    collect_unbound_phs_rec(def_root, bindings, unbound_phs, seen_unbound);

    cli_expand_prompt_handler default_cli;
    expand_prompt_handler* active_prompt = prompt ? prompt : &default_cli;

    unordered_set<size_t> prompted_vars;
    for(size_t ph_id:unbound_phs){
        while(true){
            string user_in = active_prompt->request_placeholder_input(ph_id);
            vector<pair<size_t, bool>> created_dummy;
            u_pn candidate = resolve_prompt_input(ph_id, user_in, created_dummy);
            (void)created_dummy;

            bool cand_cap = false;
            unordered_set<size_t> local_pv;
            unordered_set<size_t> local_extra_marker;
            unordered_set<size_t> cand_free = collect_free_var_ids(candidate.get());
            if(symbol_table[ph_id].type == stype::pv){
                size_t pv = extract_var_id(candidate.get());
                local_pv.insert(pv);
            }else{
                for(size_t fv:cand_free) if(enclosing_binders.count(fv)) cand_cap = true;
                local_extra_marker.insert(ph_id);
            }

            bindings[ph_id] = std::move(candidate);
            unordered_map<size_t, size_t> def_binders;
            unordered_set<size_t> def_macro_bound;
            bool any_cap = false, prompt_cap = false;
            check_def_capture_rec(def_root, bindings, enclosing_binders, def_binders, def_macro_bound,
                                  symbol_table[ph_id].type == stype::pv ? local_pv : local_extra_marker,
                                  spliced_arg_roots, any_cap, prompt_cap);
            if(cand_cap || prompt_cap){
                if(!active_prompt->confirm_variable_capture(
                        "it will lead to variable capture so satisfiability will be changed. Proceed?")){
                    bindings.erase(ph_id);
                    continue;
                }
                out_capture = true;
            }
            for(size_t lv:local_pv) prompted_vars.insert(lv);
            break;
        }
    }

    unordered_map<size_t, size_t> def_binders;
    unordered_set<size_t> def_macro_bound;
    bool final_any_cap = false, dummy_pc = false;
    check_def_capture_rec(def_root, bindings, enclosing_binders, def_binders, def_macro_bound,
                          prompted_vars, spliced_arg_roots, final_any_cap, dummy_pc);
    if(final_any_cap) out_capture = true;

    u_pn expanded = instantiate_def_ast_rec(def_root, bindings);
    set_leading_space(expanded.get(), get_leading_space(match.matched_node));
    expanded->origin_placeholder = match.matched_node->origin_placeholder;
    return expanded;
}

static u_pn replace_at_path(const node* cur, const vs_t& path, size_t idx, u_pn replacement){
    if(idx == path.size()) return replacement;
    const auto* in = dynamic_cast<const Internal*>(cur);
    if(idx + 1 == path.size() && is_t_wrapper_to_u(in) &&
       get_lhs_id(replacement.get()) == pre_defined_map["T"]){
        set_leading_space(replacement.get(), get_leading_space(in));
        replacement->origin_placeholder = in->origin_placeholder;
        return replacement;
    }
    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    res->children.reserve(in->children.size());
    for(size_t i=0; i<in->children.size(); ++i){
        if(i == path[idx]){
            u_pn child_rep = replace_at_path(in->children[i].get(), path, idx + 1, std::move(replacement));
            if(idx + 1 == path.size() && !is_t_wrapper_to_u(in))
                child_rep = coalesce_term_node(std::move(child_rep), rule_table[in->rule_id]->first.RHS[i]);
            res->children.push_back(std::move(child_rep));
        }else res->children.push_back(copy_ast(in->children[i].get()));
    }
    return res;
}

subst_result expand_macro_occurrence(const node* target, const expansion_match& match, expand_prompt_handler* prompt){
    if(!target || !match.matched_node) throw runtime_error("Invalid target or match passed to expand_macro_occurrence");
    unordered_set<size_t> enclosing;
    collect_enclosing_binders_at_path(target, match.path, 0, enclosing);
    bool capture = false;
    u_pn sub = expand_match_subtree(match, enclosing, prompt, capture);
    u_pn full = replace_at_path(target, match.path, 0, std::move(sub));
    return subst_result{std::move(full), capture};
}

static u_pn expand_all_postorder_rec(const node* cur, size_t macro_id, expand_prompt_handler* prompt,
                                      unordered_set<size_t>& enclosing, bool& out_capture){
    if(!cur) return nullptr;
    u_pn rebuilt;
    if(const auto* lf = dynamic_cast<const leaf*>(cur)){
        rebuilt = copy_ast(lf);
    }else{
        const auto* in = dynamic_cast<const Internal*>(cur);
        size_t bv = INVALID_SYM;
        bool is_binder = is_binder_node(in, bv) && is_var_kind(symbol_table[bv].type);
        auto rit = rule_to_symbol.find(in->rule_id);
        unordered_set<size_t> added_enc;
        if(rit != rule_to_symbol.end()){
            auto vit = var_table.find(rit->second);
            if(vit != var_table.end()){
                for(size_t v:vit->second.explicit_bound) if(enclosing.insert(v).second) added_enc.insert(v);
                for(size_t v:vit->second.implicit_bound) if(enclosing.insert(v).second) added_enc.insert(v);
            }
        }

        auto res = std::make_unique<Internal>();
        res->origin_placeholder = in->origin_placeholder;
        res->rule_id = in->rule_id;
        res->children.reserve(in->children.size());
        for(size_t i=0; i<in->children.size(); ++i){
            bool inserted_bv = false;
            if(is_binder && i == 2 && !enclosing.count(bv)){ enclosing.insert(bv); inserted_bv = true; }
            u_pn ch_out = expand_all_postorder_rec(in->children[i].get(), macro_id, prompt, enclosing, out_capture);
            if(!is_t_wrapper_to_u(in))
                ch_out = coalesce_term_node(std::move(ch_out), rule_table[in->rule_id]->first.RHS[i]);
            res->children.push_back(std::move(ch_out));
            if(inserted_bv) enclosing.erase(bv);
        }
        for(size_t v:added_enc) enclosing.erase(v);
        rebuilt = std::move(res);
    }

    if(is_t_wrapper_to_u(rebuilt.get())){
        const auto* rin = dynamic_cast<const Internal*>(rebuilt.get());
        expansion_match m;
        if(extract_match_from_node(rin->children[0].get(), macro_id, m)){
            u_pn rep = expand_match_subtree(m, enclosing, prompt, out_capture);
            if(get_lhs_id(rep.get()) == pre_defined_map["T"]){
                set_leading_space(rep.get(), get_leading_space(rebuilt.get()));
                rep->origin_placeholder = rebuilt->origin_placeholder;
                return rep;
            }
            auto wrap = std::make_unique<Internal>();
            wrap->origin_placeholder = rebuilt->origin_placeholder;
            wrap->rule_id = rin->rule_id;
            wrap->children.push_back(std::move(rep));
            return wrap;
        }
        if(get_lhs_id(rin->children[0].get()) == pre_defined_map["T"]){
            set_leading_space(rin->children[0].get(), get_leading_space(rebuilt.get()));
            rin->children[0]->origin_placeholder = rebuilt->origin_placeholder;
            return copy_ast(rin->children[0].get());
        }
        return rebuilt;
    }

    expansion_match m;
    if(extract_match_from_node(rebuilt.get(), macro_id, m)){
        return expand_match_subtree(m, enclosing, prompt, out_capture);
    }
    return rebuilt;
}

subst_result expand_nth_macro(const node* target, size_t macro_id, size_t nth, expand_prompt_handler* prompt){
    if(!target) throw runtime_error("Null AST passed to expand_nth_macro");
    if(nth == 0){
        unordered_set<size_t> enclosing;
        bool capture = false;
        u_pn out = expand_all_postorder_rec(target, macro_id, prompt, enclosing, capture);
        return subst_result{std::move(out), capture};
    }
    vector<expansion_match> matches = find_macro_occurrences(target, macro_id);
    if(nth > matches.size()) throw runtime_error("Macro occurrence index out of range");
    return expand_macro_occurrence(target, matches[nth - 1], prompt);
}

// ======================= Non-Interactive Unfold Matcher =======================

static bool unify_def_vs_unfolded(const node* def_node, const node* unf_node,
                                  const unordered_map<size_t, const node*>& fixed_bindings,
                                  unordered_map<size_t, const node*>& guessed){
    if(!def_node || !unf_node) return false;
    if(const auto* lf = dynamic_cast<const leaf*>(def_node)){
        size_t sid = lf->symbol_id;
        if(is_reg_ph_kind(symbol_table[sid].type)){
            auto fit = fixed_bindings.find(sid);
            if(fit != fixed_bindings.end()) return ast_equals(fit->second, unf_node, false);
            auto git = guessed.find(sid);
            if(git != guessed.end()) return ast_equals(git->second, unf_node, false);
            if(symbol_table[sid].type == stype::pv){
                size_t uv = extract_var_id(unf_node);
                if(uv == INVALID_SYM || !is_var_kind(symbol_table[uv].type)) return false;
            }else if(symbol_table[sid].type == stype::pu && is_bare_var_term(unf_node)){
                return false;
            }
            guessed[sid] = unf_node;
            return true;
        }
        const auto* ulf = dynamic_cast<const leaf*>(unf_node);
        return ulf && ulf->symbol_id == sid;
    }

    const auto* din = dynamic_cast<const Internal*>(def_node);
    size_t single_ph = find_single_placeholder_leaf(din);
    if(single_ph != INVALID_SYM){
        auto fit = fixed_bindings.find(single_ph);
        if(fit != fixed_bindings.end()) return ast_equals(fit->second, unf_node, false);
        auto git = guessed.find(single_ph);
        if(git != guessed.end()) return ast_equals(git->second, unf_node, false);
        if(symbol_table[single_ph].type == stype::pv){
            size_t uv = extract_var_id(unf_node);
            if(uv == INVALID_SYM || !is_var_kind(symbol_table[uv].type)) return false;
        }else if(symbol_table[single_ph].type == stype::pu && is_bare_var_term(unf_node)){
            return false;
        }
        guessed[single_ph] = unf_node;
        return true;
    }

    const auto* uin = dynamic_cast<const Internal*>(unf_node);
    if(!uin || din->rule_id != uin->rule_id || din->children.size() != uin->children.size()) return false;
    for(size_t i=0; i<din->children.size(); ++i){
        if(!unify_def_vs_unfolded(din->children[i].get(), uin->children[i].get(), fixed_bindings, guessed))
            return false;
    }
    return true;
}

class UnfoldAutoPrompt: public expand_prompt_handler{
    const unordered_map<size_t, const node*>& guessed_;
public:
    explicit UnfoldAutoPrompt(const unordered_map<size_t, const node*>& g): guessed_(g){}
    string request_placeholder_input(size_t ph_id) override{
        auto it = guessed_.find(ph_id);
        if(it == guessed_.end()) throw runtime_error("Unmatched placeholder during unfold");
        return ast_to_string(it->second);
    }
    bool confirm_variable_capture(const string&) override{
        return false;// unfold preserves soundness only when no capture occurs
    }
};

static bool try_unfold_single_match(const node* folded, const node* unfolded, const expansion_match& m){
    // Locate subtree in unfolded corresponding to m.path (or parent T->U wrapper when U expands to a T-root).
    vs_t eff_path = m.path;
    const node* parent_in_folded = nullptr;
    if(!m.path.empty()){
        const node* p = folded;
        for(size_t i=0; i + 1 < m.path.size(); ++i) p = dynamic_cast<const Internal*>(p)->children[m.path[i]].get();
        parent_in_folded = p;
    }

    const node* cur_u = unfolded;
    for(size_t i=0; i<eff_path.size(); ++i){
        const auto* uin = dynamic_cast<const Internal*>(cur_u);
        if(!uin || eff_path[i] >= uin->children.size()) return false;
        if(i + 1 == eff_path.size() && parent_in_folded && is_t_wrapper_to_u(parent_in_folded) &&
           !is_t_wrapper_to_u(cur_u)){
            break;// T->U in folded was replaced directly by a T-rooted AST in unfolded
        }
        cur_u = uin->children[eff_path[i]].get();
    }

    unordered_map<size_t, const node*> fixed;
    for(const auto& [ph, sub]:m.standard_bindings) fixed[ph] = sub;

    TempRepBindingsGuard rep_guard;
    u_pn parsed_raw;
    const node* def_root = nullptr;
    auto raw_it = raw_macro_defs.find(m.macro_id);
    if(raw_it != raw_macro_defs.end()){
        auto srit = symbol_to_rule.find(m.macro_id);
        string nt = (srit != symbol_to_rule.end() &&
                     rule_table[srit->second]->first.LHS == pre_defined_map.at("U")) ? "T" : "F";
        auto [sp, tok] = unroll_raw_definition(raw_it->second, m.repetition_count, rep_guard);
        parsed_raw = parse_tokens(tok, sp, pre_defined_map.at(nt));
        def_root = parsed_raw.get();
        for(const auto& [dph, tvec]:rep_guard.dist_to_temp_phs){
            auto seq_it = m.distinct_sequences.find(dph);
            for(size_t i=0; i<tvec.size(); ++i){
                if(tvec[i] == INVALID_SYM || seq_it == m.distinct_sequences.end() || i >= seq_it->second.size()) continue;
                fixed[tvec[i]] = seq_it->second[i];
            }
        }
    }else{
        auto ast_it = ast_table.find(m.macro_id);
        if(ast_it == ast_table.end() || !ast_it->second) return false;
        def_root = ast_it->second.get();
    }

    unordered_map<size_t, const node*> guessed;
    if(!unify_def_vs_unfolded(def_root, cur_u, fixed, guessed)) return false;

    try{
        UnfoldAutoPrompt prompt(guessed);
        subst_result res = expand_macro_occurrence(folded, m, &prompt);
        return !res.satisfiability_changed && ast_equals(res.ast.get(), unfolded, false);
    }catch(const std::exception&){
        return false;
    }
}

static void collect_candidate_macros(const node* n, vector<size_t>& out, unordered_set<size_t>& seen){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if((ast_table.count(lf->symbol_id) || raw_macro_defs.count(lf->symbol_id)) && seen.insert(lf->symbol_id).second)
            out.push_back(lf->symbol_id);
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    auto rit = rule_to_symbol.find(in->rule_id);
    if(rit != rule_to_symbol.end()){
        if((ast_table.count(rit->second) || raw_macro_defs.count(rit->second)) && seen.insert(rit->second).second)
            out.push_back(rit->second);
    }
    for(const auto& ch:in->children) collect_candidate_macros(ch.get(), out, seen);
}

bool matches_unfolding(const node* folded, const node* unfolded, size_t macro_id, size_t nth){
    if(!folded || !unfolded) return false;
    vs_t candidates;
    if(macro_id != INVALID_SYM) candidates.push_back(macro_id);
    else{
        unordered_set<size_t> seen;
        collect_candidate_macros(folded, candidates, seen);
    }

    for(size_t mid:candidates){
        vector<expansion_match> occs = find_macro_occurrences(folded, mid);
        if(occs.empty()) continue;
        if(nth >= 1){
            if(nth <= occs.size() && try_unfold_single_match(folded, unfolded, occs[nth - 1])) return true;
        }else{
            // nth == 0: check expanding all occurrences (when no unbound prompts) OR any single occurrence match
            bool has_unbound = false;
            vs_t unbound;
            unordered_set<size_t> seen_u;
            if(auto ait = ast_table.find(mid); ait != ast_table.end() && ait->second){
                unordered_map<size_t, u_pn> tmp_b;
                for(const auto& [p, s]:occs[0].standard_bindings) tmp_b[p] = copy_ast(s);
                collect_unbound_phs_rec(ait->second.get(), tmp_b, unbound, seen_u);
                has_unbound = !unbound.empty();
            }
            if(!has_unbound){
                try{
                    UnfoldAutoPrompt empty_p({});
                    subst_result res = expand_nth_macro(folded, mid, 0, &empty_p);
                    if(!res.satisfiability_changed && ast_equals(res.ast.get(), unfolded, false)) return true;
                }catch(const std::exception&){}
            }
            for(const auto& m:occs){
                if(try_unfold_single_match(folded, unfolded, m)) return true;
            }
        }
    }
    return false;
}

// ======================= Schema Instantiation (`is` command) =======================

static size_t find_exp_rule_id(size_t lhs, const vs_t& rhs){
    auto it = rule_map.lower_bound(production_rule(lhs, rhs, -FLT_MAX));
    if(it != rule_map.end() && it->first.LHS == lhs && it->first.RHS == rhs) return it->second;
    return INVALID_SYM;
}

static bool extract_slot_signature(size_t sym_id, vs_t& out_slots){
    out_slots.clear();
    auto srit = symbol_to_rule.find(sym_id);
    if(srit == symbol_to_rule.end()) return true;// 0-ary primitive (nv/av/c)
    auto sit = rule_slot_placeholders.find(srit->second);
    if(sit == rule_slot_placeholders.end()) return true;
    for(size_t ph:sit->second) if(ph != INVALID_SYM) out_slots.push_back(ph);
    return true;
}

bool are_names_similar(size_t schema_id, size_t concrete_id){
    if(schema_id >= symbol_table.size() || concrete_id >= symbol_table.size()) return false;
    stype st = symbol_table[schema_id].type;
    stype ct = symbol_table[concrete_id].type;
    if(!is_schema_type(st)) return false;

    bool fn_ok = is_function_like(st) && (is_function_like(ct) || (st == stype::ts && (ct == stype::c || is_var_kind(ct))));
    bool rel_ok = is_relation_like(st) && is_relation_like(ct);
    if(!fn_ok && !rel_ok) return false;

    vs_t s_slots, c_slots;
    extract_slot_signature(schema_id, s_slots);
    extract_slot_signature(concrete_id, c_slots);
    if(s_slots.size() != c_slots.size()) return false;

    // Require slot-type compatibility and forbid concrete repeated-placeholder constraints absent from schema.
    unordered_map<size_t, size_t> concrete_to_schema_ph;
    for(size_t j=0; j<s_slots.size(); ++j){
        size_t sph = s_slots[j], cph = c_slots[j];
        stype sk = symbol_table[sph].type, ck = symbol_table[cph].type;
        if(sk == stype::R){
            if(sph != cph) return false;
        }else if(sk != ck){
            return false;
        }
        auto [it, inserted] = concrete_to_schema_ph.emplace(cph, sph);
        if(!inserted && it->second != sph) return false;
    }
    return true;
}

static bool has_concrete_bound_capture(size_t concrete_id, const vector<const node*>& args){
    unordered_set<size_t> c_bound;
    if(auto vit = var_table.find(concrete_id); vit != var_table.end()){
        for(size_t v:vit->second.explicit_bound) c_bound.insert(v);
        for(size_t v:vit->second.implicit_bound) c_bound.insert(v);
    }
    if(c_bound.empty()) return false;
    for(const node* arg:args){
        unordered_set<size_t> af = collect_free_var_ids(arg);
        for(size_t fv:af) if(c_bound.count(fv)) return true;
    }
    return false;
}

static bool has_enclosing_capture(size_t concrete_id, const unordered_set<size_t>& enclosing){
    if(enclosing.empty()) return false;
    if(is_var_kind(symbol_table[concrete_id].type)) return enclosing.count(concrete_id) > 0;
    auto vit = var_table.find(concrete_id);
    if(vit == var_table.end()) return false;
    for(size_t v:vit->second.explicit_free) if(enclosing.count(v)) return true;
    for(size_t v:vit->second.implicit_free) if(enclosing.count(v)) return true;
    return false;
}

static u_pn make_leaf_node(size_t sym_id, size_t space){
    auto lf = std::make_unique<leaf>();
    lf->symbol_id = sym_id;
    lf->space = space;
    return lf;
}

static u_pn instantiate_schema_match_subtree(const expansion_match& m, size_t schema_id, size_t concrete_id,
                                             const unordered_set<size_t>& enclosing, bool& out_capture){
    vector<const node*> args;
    if(const auto* min = dynamic_cast<const Internal*>(m.matched_node)){
        auto srit = symbol_to_rule.find(schema_id);
        if(srit != symbol_to_rule.end()){
            auto sit = rule_slot_placeholders.find(srit->second);
            if(sit != rule_slot_placeholders.end()){
                for(size_t i=0; i<sit->second.size() && i<min->children.size(); ++i){
                    if(sit->second[i] != INVALID_SYM) args.push_back(min->children[i].get());
                }
            }
        }
    }

    if(has_enclosing_capture(concrete_id, enclosing) || has_concrete_bound_capture(concrete_id, args))
        out_capture = true;

    u_pn out;
    auto crit = symbol_to_rule.find(concrete_id);
    if(crit == symbol_to_rule.end()){
        size_t t_id = pre_defined_map.at("T"), v_id = pre_defined_map.at("V");
        if(is_var_kind(symbol_table[concrete_id].type)){
            size_t vr = find_exp_rule_id(v_id, {concrete_id});
            size_t tr = find_exp_rule_id(t_id, {v_id});
            if(vr != INVALID_SYM && tr != INVALID_SYM){
                auto vn = std::make_unique<Internal>();
                vn->rule_id = vr;
                vn->children.push_back(make_leaf_node(concrete_id, 0));
                auto tn = std::make_unique<Internal>();
                tn->rule_id = tr;
                tn->children.push_back(std::move(vn));
                out = std::move(tn);
            }else out = make_leaf_node(concrete_id, 0);
        }else{
            size_t tr = find_exp_rule_id(t_id, {concrete_id});
            if(tr != INVALID_SYM){
                auto tn = std::make_unique<Internal>();
                tn->rule_id = tr;
                tn->children.push_back(make_leaf_node(concrete_id, 0));
                out = std::move(tn);
            }else out = make_leaf_node(concrete_id, 0);
        }
    }else{
        size_t rid = crit->second;
        const production_rule& pr = rule_table[rid]->first;
        const vs_t& c_slots = rule_slot_placeholders.count(rid) ? rule_slot_placeholders.at(rid) : vs_t{};
        size_t rp_id = lookup_sym_or_invalid(")");

        auto in = std::make_unique<Internal>();
        in->rule_id = rid;
        in->children.reserve(pr.RHS.size());
        size_t aj = 0;
        for(size_t i=0; i<pr.RHS.size(); ++i){
            size_t sp = (i == 0 || pr.RHS[i] == rp_id) ? 0 : 1;
            if(i < c_slots.size() && c_slots[i] != INVALID_SYM){
                u_pn arg = coalesce_term_node(copy_ast(args[aj++]), pr.RHS[i]);
                arg->origin_placeholder = c_slots[i];
                set_leading_space(arg.get(), sp);
                in->children.push_back(std::move(arg));
            }else{
                in->children.push_back(make_leaf_node(pr.RHS[i], sp));
            }
        }
        out = std::move(in);
    }

    set_leading_space(out.get(), get_leading_space(m.matched_node));
    out->origin_placeholder = m.matched_node->origin_placeholder;
    return out;
}

static u_pn instantiate_all_postorder_rec(const node* cur, size_t schema_id, size_t concrete_id,
                                          unordered_set<size_t>& enclosing, bool& out_capture){
    if(!cur) return nullptr;
    u_pn rebuilt;
    if(const auto* lf = dynamic_cast<const leaf*>(cur)){
        rebuilt = copy_ast(lf);
    }else{
        const auto* in = dynamic_cast<const Internal*>(cur);
        size_t bv = INVALID_SYM;
        bool is_binder = is_binder_node(in, bv) && is_var_kind(symbol_table[bv].type);
        auto rit = rule_to_symbol.find(in->rule_id);
        unordered_set<size_t> added_enc;
        if(rit != rule_to_symbol.end()){
            auto vit = var_table.find(rit->second);
            if(vit != var_table.end()){
                for(size_t v:vit->second.explicit_bound) if(enclosing.insert(v).second) added_enc.insert(v);
                for(size_t v:vit->second.implicit_bound) if(enclosing.insert(v).second) added_enc.insert(v);
            }
        }

        auto res = std::make_unique<Internal>();
        res->origin_placeholder = in->origin_placeholder;
        res->rule_id = in->rule_id;
        res->children.reserve(in->children.size());
        for(size_t i=0; i<in->children.size(); ++i){
            bool inserted_bv = false;
            if(is_binder && i == 2 && !enclosing.count(bv)){ enclosing.insert(bv); inserted_bv = true; }
            u_pn ch_out = instantiate_all_postorder_rec(in->children[i].get(), schema_id, concrete_id, enclosing, out_capture);
            if(!is_t_wrapper_to_u(in))
                ch_out = coalesce_term_node(std::move(ch_out), rule_table[in->rule_id]->first.RHS[i]);
            res->children.push_back(std::move(ch_out));
            if(inserted_bv) enclosing.erase(bv);
        }
        for(size_t v:added_enc) enclosing.erase(v);
        rebuilt = std::move(res);
    }

    if(is_t_wrapper_to_u(rebuilt.get())){
        const auto* rin = dynamic_cast<const Internal*>(rebuilt.get());
        expansion_match m;
        if(extract_match_from_node(rin->children[0].get(), schema_id, m)){
            u_pn rep = instantiate_schema_match_subtree(m, schema_id, concrete_id, enclosing, out_capture);
            if(get_lhs_id(rep.get()) == pre_defined_map["T"]){
                set_leading_space(rep.get(), get_leading_space(rebuilt.get()));
                rep->origin_placeholder = rebuilt->origin_placeholder;
                return rep;
            }
            auto wrap = std::make_unique<Internal>();
            wrap->origin_placeholder = rebuilt->origin_placeholder;
            wrap->rule_id = rin->rule_id;
            wrap->children.push_back(std::move(rep));
            return wrap;
        }
        if(get_lhs_id(rin->children[0].get()) == pre_defined_map["T"]){
            set_leading_space(rin->children[0].get(), get_leading_space(rebuilt.get()));
            rin->children[0]->origin_placeholder = rebuilt->origin_placeholder;
            return copy_ast(rin->children[0].get());
        }
        return rebuilt;
    }

    expansion_match m;
    if(extract_match_from_node(rebuilt.get(), schema_id, m))
        return instantiate_schema_match_subtree(m, schema_id, concrete_id, enclosing, out_capture);
    return rebuilt;
}

subst_result instantiate_schema_nth(const node* target, size_t schema_id, size_t concrete_id, size_t nth){
    if(!target) throw runtime_error("Null AST passed to instantiate_schema_nth");
    if(!are_names_similar(schema_id, concrete_id))
        throw runtime_error("Schema and replacement object do not have similar name arguments");

    if(nth == 0){
        unordered_set<size_t> enclosing;
        bool cap = false;
        u_pn out = instantiate_all_postorder_rec(target, schema_id, concrete_id, enclosing, cap);
        return subst_result{std::move(out), cap};
    }

    vector<expansion_match> matches = find_macro_occurrences(target, schema_id);
    if(nth > matches.size()) throw runtime_error("Schema occurrence index out of range");
    const expansion_match& m = matches[nth - 1];
    unordered_set<size_t> enclosing;
    collect_enclosing_binders_at_path(target, m.path, 0, enclosing);
    bool cap = false;
    u_pn sub = instantiate_schema_match_subtree(m, schema_id, concrete_id, enclosing, cap);
    u_pn full = replace_at_path(target, m.path, 0, std::move(sub));
    return subst_result{std::move(full), cap};
}
