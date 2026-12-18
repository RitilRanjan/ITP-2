#include "Prover.h"
#include <algorithm>
#include <initializer_list>

static constexpr size_t INVALID_SYM = static_cast<size_t>(-1);

static size_t sym_id_of(const string& name){
    auto it = symbol_map.find(name);
    return it == symbol_map.end() ? INVALID_SYM : it->second;
}
static size_t predef_id_of(const string& name){
    auto it = pre_defined_map.find(name);
    return it == pre_defined_map.end() ? INVALID_SYM : it->second;
}
static inline bool is_var_kind(stype t){
    return t == stype::nv || t == stype::av;
}
static bool is_placeholder_kind(stype t){
    return t == stype::pv || t == stype::pu || t == stype::pt || t == stype::pf ||
           t == stype::dv || t == stype::du || t == stype::dt || t == stype::df || t == stype::R;
}
static bool has_placeholders(const node* n){
    if(!n) return false;
    if(const auto* lf = dynamic_cast<const leaf*>(n)) return is_placeholder_kind(symbol_table[lf->symbol_id].type);
    const auto* in = dynamic_cast<const Internal*>(n);
    for(const auto& ch:in->children) if(has_placeholders(ch.get())) return true;
    return false;
}

// Unwraps single-child P wrapper rules and redundant parentheses ( T ) / ( F ) / ( PF ).
static const node* unwrap_f(const node* n){
    size_t p_id = predef_id_of("P"), lp = sym_id_of("("), rp = sym_id_of(")");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == p_id){
            n = in->children[0].get();
            continue;
        }
        if(in->children.size() == 3){
            const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
            const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
            if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp){
                n = in->children[1].get();
                continue;
            }
        }
        break;
    }
    return n;
}
static const node* unwrap_p_only(const node* n){
    size_t p_id = predef_id_of("P");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == p_id) n = in->children[0].get();
        else break;
    }
    return n;
}

// Unwraps P, parentheses, and non-terminal chain rules (T->U, T->V, V->var_leaf) without touching user macros.
static const node* unwrap_term_chain(const node* n){
    size_t p_id = predef_id_of("P"), t_id = predef_id_of("T");
    size_t u_id = predef_id_of("U"), v_id = predef_id_of("V");
    size_t lp = sym_id_of("("), rp = sym_id_of(")");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        size_t lhs = rule_table[in->rule_id]->first.LHS;
        const vs_t& rhs = rule_table[in->rule_id]->first.RHS;
        if(in->children.size() == 1){
            if(lhs == p_id){ n = in->children[0].get(); continue; }
            if(lhs == t_id && rhs.size() == 1 && (rhs[0] == u_id || rhs[0] == v_id)){
                n = in->children[0].get();
                continue;
            }
            if(lhs == v_id && !rule_to_symbol.count(in->rule_id)){
                if(const auto* lf = dynamic_cast<const leaf*>(in->children[0].get())){
                    if(is_var_kind(symbol_table[lf->symbol_id].type)) return lf;
                }
            }
        }
        if(in->children.size() == 3){
            const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
            const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
            if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp){
                n = in->children[1].get();
                continue;
            }
        }
        break;
    }
    return n;
}
static bool as_var(const node* n, size_t& out_var){
    const node* u = unwrap_term_chain(n);
    const auto* lf = dynamic_cast<const leaf*>(u);
    if(!lf || !is_var_kind(symbol_table[lf->symbol_id].type)) return false;
    out_var = lf->symbol_id;
    return true;
}
static bool is_term_node(const node* n){
    const node* u = unwrap_f(n);
    if(!u) return false;
    if(const auto* lf = dynamic_cast<const leaf*>(u)){
        stype t = symbol_table[lf->symbol_id].type;
        return is_var_kind(t) || t == stype::c || is_function_like(t);
    }
    const auto* in = dynamic_cast<const Internal*>(u);
    size_t lhs = rule_table[in->rule_id]->first.LHS;
    return lhs == predef_id_of("T") || lhs == predef_id_of("U") || lhs == predef_id_of("V");
}
static bool is_fol_formula(const node* n){
    const node* u = unwrap_p_only(n);
    const auto* in = dynamic_cast<const Internal*>(u);
    if(in) return rule_table[in->rule_id]->first.LHS == predef_id_of("F");
    return false;
}
static bool is_prop_or_fol_formula(const node* n){
    const node* u = unwrap_p_only(n);
    const auto* in = dynamic_cast<const Internal*>(u);
    if(!in) return false;
    size_t lhs = rule_table[in->rule_id]->first.LHS;
    return lhs == predef_id_of("F") || lhs == predef_id_of("PF");
}
static bool is_binder_op(size_t sym_id){
    return sym_id == sym_id_of("∀") || sym_id == sym_id_of("∃") ||
           sym_id == sym_id_of("ε") || sym_id == sym_id_of("ι");
}
static bool is_binder_node(const Internal* in, size_t& bound_var){
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || !is_binder_op(op->symbol_id)) return false;
    return as_var(in->children[1].get(), bound_var);
}

static bool decompose_unary(const node* n, size_t op_id, const node*& out_child){
    if(op_id == INVALID_SYM) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 2) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || op->symbol_id != op_id) return false;
    out_child = in->children[1].get();
    return true;
}
static bool decompose_bin(const node* n, size_t op_id, const node*& out_l, const node*& out_r){
    if(op_id == INVALID_SYM) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
    if(!op || op->symbol_id != op_id) return false;
    out_l = in->children[0].get();
    out_r = in->children[2].get();
    return true;
}
static bool decompose_quant(const node* n, size_t q_id, size_t& out_var, const node*& out_body){
    if(q_id == INVALID_SYM) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 3) return false;
    const auto* q = dynamic_cast<const leaf*>(in->children[0].get());
    if(!q || q->symbol_id != q_id) return false;
    if(!as_var(in->children[1].get(), out_var)) return false;
    out_body = in->children[2].get();
    return true;
}
static bool decompose_eq(const node* n, const node*& out_l, const node*& out_r){
    return decompose_bin(n, sym_id_of("="), out_l, out_r);
}
static bool decompose_in(const node* n, const node*& out_l, const node*& out_r){
    return decompose_bin(n, sym_id_of("∈"), out_l, out_r);
}
static bool decompose_eq_vars(const node* n, size_t& v1, size_t& v2){
    const node *l = nullptr, *r = nullptr;
    return decompose_eq(n, l, r) && as_var(l, v1) && as_var(r, v2);
}
static bool eq_unordered_vars(const node* n, size_t a, size_t b){
    size_t l = 0, r = 0;
    return decompose_eq_vars(n, l, r) && ((l == a && r == b) || (l == b && r == a));
}
static bool neq_unordered_vars(const node* n, size_t a, size_t b){
    const node* inner = nullptr;
    return decompose_unary(n, sym_id_of("¬"), inner) && eq_unordered_vars(inner, a, b);
}
static bool in_vars(const node* n, size_t elem, size_t set_v){
    const node *l = nullptr, *r = nullptr;
    size_t lv = 0, rv = 0;
    return decompose_in(n, l, r) && as_var(l, lv) && as_var(r, rv) && lv == elem && rv == set_v;
}
static bool in_var_term(const node* n, size_t elem, const node*& out_term){
    const node *l = nullptr, *r = nullptr;
    size_t lv = 0;
    if(!decompose_in(n, l, r) || !as_var(l, lv) || lv != elem) return false;
    out_term = unwrap_term_chain(r);
    return true;
}
static bool in_var_exact_term(const node* n, size_t elem, const node* term){
    const node* t = nullptr;
    return in_var_term(n, elem, t) && ast_equals(t, unwrap_term_chain(term), true);
}
static bool eq_unordered_terms(const node* n, const node* t1, const node* t2){
    const node *l = nullptr, *r = nullptr;
    if(!decompose_eq(n, l, r)) return false;
    const node* ul = unwrap_term_chain(l), *ur = unwrap_term_chain(r);
    const node* u1 = unwrap_term_chain(t1), *u2 = unwrap_term_chain(t2);
    return (ast_equals(ul, u1, true) && ast_equals(ur, u2, true)) ||
           (ast_equals(ul, u2, true) && ast_equals(ur, u1, true));
}
static bool eq_with_var_extract(const node* n, size_t v, const node*& out_term){
    const node *l = nullptr, *r = nullptr;
    if(!decompose_eq(n, l, r)) return false;
    size_t lv = 0, rv = 0;
    if(as_var(l, lv) && lv == v){ out_term = unwrap_term_chain(r); return true; }
    if(as_var(r, rv) && rv == v){ out_term = unwrap_term_chain(l); return true; }
    return false;
}

static void flatten_conj(const node* n, vector<const node*>& out){
    const node *l = nullptr, *r = nullptr;
    if(decompose_bin(n, sym_id_of("∧"), l, r)){
        flatten_conj(l, out);
        flatten_conj(r, out);
        return;
    }
    out.push_back(unwrap_f(n));
}
static bool distinct_vars(std::initializer_list<size_t> vars){
    for(auto it1 = vars.begin(); it1 != vars.end(); ++it1){
        for(auto it2 = std::next(it1); it2 != vars.end(); ++it2){
            if(*it1 == *it2) return false;
        }
    }
    return true;
}
static bool is_free_in_ast(size_t var_id, const node* root){
    var_summary vs = analyze_variables(root);
    return vs.explicit_free.count(var_id) || vs.implicit_free.count(var_id);
}
static size_t zero_ary_def_id(const node* n){
    n = unwrap_term_chain(n);
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        auto it = ast_table.find(lf->symbol_id);
        if(it != ast_table.end() && it->second && !has_placeholders(it->second.get())) return lf->symbol_id;
        return INVALID_SYM;
    }
    if(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1){
            if(const auto* lf = dynamic_cast<const leaf*>(in->children[0].get())){
                auto it = ast_table.find(lf->symbol_id);
                if(it != ast_table.end() && it->second && !has_placeholders(it->second.get())) return lf->symbol_id;
            }
        }
        auto rit = rule_to_symbol.find(in->rule_id);
        if(rit != rule_to_symbol.end() && in->children.size() == 1){
            auto it = ast_table.find(rit->second);
            if(it != ast_table.end() && it->second && !has_placeholders(it->second.get())) return rit->second;
        }
    }
    return INVALID_SYM;
}
static void push_macro_bound(size_t sym_id, unordered_set<size_t>& macro_bound, vector<size_t>& pushed){
    auto it = var_table.find(sym_id);
    if(it == var_table.end()) return;
    for(size_t v:it->second.explicit_bound){
        if(macro_bound.insert(v).second) pushed.push_back(v);
    }
    for(size_t v:it->second.implicit_bound){
        if(macro_bound.insert(v).second) pushed.push_back(v);
    }
}
static void pop_macro_bound(unordered_set<size_t>& macro_bound, const vector<size_t>& pushed){
    for(size_t v:pushed) macro_bound.erase(v);
}

// ======================= Logical Axioms E1..E3, Q1..Q2 =======================

bool axiom_E1(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    const node *lhs = nullptr, *rhs = nullptr;
    if(!decompose_eq(formula, lhs, rhs)) return false;
    return ast_equals(unwrap_term_chain(lhs), unwrap_term_chain(rhs), true);
}
static bool has_var_pair(const vector<pair<size_t, size_t>>& pairs, size_t x, size_t y){
    for(const auto& p:pairs) if(p.first == x && p.second == y) return true;
    return false;
}

// Zero-allocation congruence matcher for E2 and E3 across explicit leaves and 0-ary definitions.
static bool match_congruence_rec(const node* a, const node* b, const vector<pair<size_t, size_t>>& pairs,
    unordered_map<size_t, size_t>& binders, unordered_set<size_t>& macro_bound, size_t depth){
    if(depth > 64 || !a || !b) return false;
    a = unwrap_term_chain(a);
    b = unwrap_term_chain(b);

    if(ast_equals(a, b, true)) return true;

    size_t va = 0, vb = 0;
    if(as_var(a, va) && as_var(b, vb)){
        if(va == vb) return true;
        if(binders.count(va)) return false;
        if(!has_var_pair(pairs, va, vb)) return false;
        if(binders.count(vb) || macro_bound.count(vb)) return false;
        return true;
    }

    size_t da = zero_ary_def_id(a), db = zero_ary_def_id(b);
    if(da != INVALID_SYM && match_congruence_rec(ast_table[da].get(), b, pairs, binders, macro_bound, depth + 1))
        return true;
    if(db != INVALID_SYM && match_congruence_rec(a, ast_table[db].get(), pairs, binders, macro_bound, depth + 1))
        return true;

    const auto* ia = dynamic_cast<const Internal*>(a);
    const auto* ib = dynamic_cast<const Internal*>(b);
    if(!ia || !ib) return false;
    if(ia->rule_id != ib->rule_id || ia->children.size() != ib->children.size()) return false;

    size_t bva = 0, bvb = 0;
    if(is_binder_node(ia, bva) && is_binder_node(ib, bvb)){
        if(bva != bvb) return false;
        ++binders[bva];
        bool ok = match_congruence_rec(ia->children[2].get(), ib->children[2].get(), pairs, binders, macro_bound, depth + 1);
        if(--binders[bva] == 0) binders.erase(bva);
        return ok;
    }

    vector<size_t> pushed;
    auto rit = rule_to_symbol.find(ia->rule_id);
    if(rit != rule_to_symbol.end()) push_macro_bound(rit->second, macro_bound, pushed);

    bool ok = true;
    for(size_t i=0; i<ia->children.size(); ++i){
        if(!match_congruence_rec(ia->children[i].get(), ib->children[i].get(), pairs, binders, macro_bound, depth + 1)){
            ok = false;
            break;
        }
    }
    pop_macro_bound(macro_bound, pushed);
    return ok;
}
static bool extract_eq_var_pairs(const node* ante, vector<pair<size_t, size_t>>& pairs){
    vector<const node*> conjuncts;
    flatten_conj(ante, conjuncts);
    if(conjuncts.empty()) return false;
    for(const node* c:conjuncts){
        size_t x = 0, y = 0;
        if(!decompose_eq_vars(c, x, y)) return false;
        pairs.emplace_back(x, y);
    }
    return true;
}
bool axiom_E2(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    if(axiom_E1(formula)) return true;// n = 0 case

    const node *ante = nullptr, *conc = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), ante, conc)) return false;

    vector<pair<size_t, size_t>> pairs;
    if(!extract_eq_var_pairs(ante, pairs)) return false;

    const node *fl = nullptr, *fr = nullptr;
    if(!decompose_eq(conc, fl, fr)) return false;

    unordered_map<size_t, size_t> binders;
    unordered_set<size_t> macro_bound;
    return match_congruence_rec(fl, fr, pairs, binders, macro_bound, 0);
}
bool axiom_E3(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    const node *ante = nullptr, *conc = nullptr;
    size_t imp_id = sym_id_of("⇒");
    if(!decompose_bin(formula, imp_id, ante, conc)) return false;

    const node *r1 = nullptr, *r2 = nullptr;
    vector<pair<size_t, size_t>> pairs;
    if(decompose_bin(conc, imp_id, r1, r2) && extract_eq_var_pairs(ante, pairs)){
        unordered_map<size_t, size_t> binders;
        unordered_set<size_t> macro_bound;
        if(match_congruence_rec(r1, r2, pairs, binders, macro_bound, 0)) return true;
    }

    unordered_map<size_t, size_t> binders;
    unordered_set<size_t> macro_bound;
    return match_congruence_rec(ante, conc, {}, binders, macro_bound, 0);// n = 0 case: R1 ⇒ R2
}

struct QMatchState{
    const node* deduced_t = nullptr;
    unordered_set<size_t> forbidden_captured;
    bool saw_unchanged_x_subtree = false;
};
static bool match_q_rec(const node* tmpl, const node* inst, size_t target_var,
                        unordered_map<size_t, size_t>& binders, unordered_set<size_t>& macro_bound,
                        QMatchState& st, size_t depth){
    if(depth > 64 || !tmpl || !inst) return false;
    const node* raw_inst = unwrap_f(inst);
    const node* u_tmpl = unwrap_term_chain(tmpl);
    const node* u_inst = unwrap_term_chain(raw_inst);

    size_t vt = 0;
    if(as_var(u_tmpl, vt) && vt == target_var && !binders.count(target_var)){
        if(!is_term_node(raw_inst)) return false;
        if(!st.deduced_t) st.deduced_t = u_inst;
        else if(!ast_equals(st.deduced_t, u_inst, true)) return false;
        for(const auto& [bv, cnt]:binders) if(cnt > 0) st.forbidden_captured.insert(bv);
        for(size_t mv:macro_bound) st.forbidden_captured.insert(mv);
        return true;
    }

    size_t dt = zero_ary_def_id(u_tmpl), di = zero_ary_def_id(u_inst);
    if(dt != INVALID_SYM && dt == di){
        if(!binders.count(target_var) && is_free_in_ast(target_var, u_tmpl))
            st.saw_unchanged_x_subtree = true;
        return true;
    }
    if(dt != INVALID_SYM && match_q_rec(ast_table[dt].get(), raw_inst, target_var, binders, macro_bound, st, depth + 1))
        return true;
    if(di != INVALID_SYM && match_q_rec(tmpl, ast_table[di].get(), target_var, binders, macro_bound, st, depth + 1))
        return true;

    const auto* lt = dynamic_cast<const leaf*>(u_tmpl);
    const auto* li = dynamic_cast<const leaf*>(u_inst);
    if(lt || li) return lt && li && lt->symbol_id == li->symbol_id;

    const auto* it = dynamic_cast<const Internal*>(u_tmpl);
    const auto* ii = dynamic_cast<const Internal*>(u_inst);
    if(it->rule_id != ii->rule_id || it->children.size() != ii->children.size()) return false;

    size_t bvt = 0, bvi = 0;
    if(is_binder_node(it, bvt) && is_binder_node(ii, bvi)){
        if(bvt != bvi) return false;
        ++binders[bvt];
        bool ok = match_q_rec(it->children[2].get(), ii->children[2].get(), target_var, binders, macro_bound, st, depth + 1);
        if(--binders[bvt] == 0) binders.erase(bvt);
        return ok;
    }

    vector<size_t> pushed;
    auto rit = rule_to_symbol.find(it->rule_id);
    if(rit != rule_to_symbol.end()){
        if(!binders.count(target_var)){
            auto vit = var_table.find(rit->second);
            if(vit != var_table.end() &&
               (vit->second.explicit_free.count(target_var) || vit->second.implicit_free.count(target_var)))
                st.saw_unchanged_x_subtree = true;
        }
        push_macro_bound(rit->second, macro_bound, pushed);
    }

    bool ok = true;
    for(size_t i=0; i<it->children.size(); ++i){
        if(!match_q_rec(it->children[i].get(), ii->children[i].get(), target_var, binders, macro_bound, st, depth + 1)){
            ok = false;
            break;
        }
    }
    pop_macro_bound(macro_bound, pushed);
    return ok;
}

static bool match_q_subst(const node* tmpl, const node* inst, size_t x_var, const node*& out_t){
    QMatchState st;
    unordered_map<size_t, size_t> binders;
    unordered_set<size_t> macro_bound;
    if(!match_q_rec(tmpl, inst, x_var, binders, macro_bound, st, 0)) return false;

    size_t tv = 0;
    if(st.saw_unchanged_x_subtree && st.deduced_t && !(as_var(st.deduced_t, tv) && tv == x_var)) return false;

    if(st.deduced_t){
        var_summary vs = analyze_variables(st.deduced_t);
        for(size_t fv:vs.explicit_free) if(st.forbidden_captured.count(fv)) return false;
        for(size_t fv:vs.implicit_free) if(st.forbidden_captured.count(fv)) return false;
    }
    out_t = st.deduced_t;
    return true;
}
bool axiom_Q1(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    const node *ante = nullptr, *conc = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), ante, conc)) return false;
    size_t x = 0;
    const node* r1 = nullptr;
    if(!decompose_quant(ante, sym_id_of("∀"), x, r1)) return false;
    const node* t = nullptr;
    return match_q_subst(r1, conc, x, t);
}
bool axiom_Q2(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    const node *ante = nullptr, *conc = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), ante, conc)) return false;
    size_t x = 0;
    const node* r2 = nullptr;
    if(!decompose_quant(conc, sym_id_of("∃"), x, r2)) return false;
    const node* t = nullptr;
    return match_q_subst(r2, ante, x, t);
}

// ======================= Inference Rules QR1, QR2, PC, PC2 =======================

static bool rule_QR_imp(const vector<const node*>& premises, const node* conclusion, const u_ss_t& assumed_vars, bool is_qr1){
    if(premises.size() != 1 || !premises[0] || !conclusion) return false;
    if(!is_fol_formula(premises[0]) || !is_fol_formula(conclusion)) return false;

    size_t imp_id = sym_id_of("⇒");
    const node *pl = nullptr, *pr = nullptr, *cl = nullptr, *cr = nullptr;
    if(!decompose_bin(premises[0], imp_id, pl, pr) || !decompose_bin(conclusion, imp_id, cl, cr))
        return false;

    const node *fixed_p = is_qr1 ? pl : pr;
    const node *body_p = is_qr1 ? pr : pl;
    const node *fixed_c = is_qr1 ? cl : cr;
    const node *quant_c = is_qr1 ? cr : cl;
    if(!ast_equals(fixed_p, fixed_c, true)) return false;

    size_t q_id = sym_id_of(is_qr1 ? "∀" : "∃");
    size_t x = 0;
    const node* body_c = nullptr;
    if(!decompose_quant(quant_c, q_id, x, body_c)) return false;

    const node* matched_t = nullptr;
    if(!match_q_subst(body_c, body_p, x, matched_t)) return false;

    // Vacuous generalization requires the quantified variable not free in the fixed side.
    if(!matched_t) return !is_free_in_ast(x, fixed_c);

    size_t y = 0;
    if(!as_var(matched_t, y)) return false;
    if(symbol_table[y].type != stype::nv || assumed_vars.count(y)) return false;
    if(is_free_in_ast(y, fixed_c)) return false;
    if(is_free_in_ast(y, quant_c)) return false;
    return true;
}
bool rule_QR1(const vector<const node*>& premises, const node* conclusion, const u_ss_t& assumed_vars){
    return rule_QR_imp(premises, conclusion, assumed_vars, true);
}
bool rule_QR2(const vector<const node*>& premises, const node* conclusion, const u_ss_t& assumed_vars){
    return rule_QR_imp(premises, conclusion, assumed_vars, false);
}
static size_t find_rule(size_t lhs, const vs_t& rhs){
    for(auto it = rule_map.lower_bound(production_rule(lhs, rhs, -1e30f));
        it != rule_map.end() && it->first.LHS == lhs && it->first.RHS == rhs; ++it){
        return it->second;
    }
    throw runtime_error("Missing required predefined grammar rule");
}
static u_pn wrap_p_node(u_pn inner, const string& nt){
    size_t p_id = predef_id_of("P"), c_id = predef_id_of(nt);
    vu_pn ch;
    ch.push_back(std::move(inner));
    auto res = std::make_unique<Internal>();
    res->rule_id = find_rule(p_id, {c_id});
    res->children = std::move(ch);
    return res;
}
static u_pn make_bin_formula(size_t nt_id, size_t op_id, u_pn l, u_pn r){
    auto op = std::make_unique<leaf>();
    op->symbol_id = op_id;
    op->space = 1;
    vu_pn ch;
    ch.push_back(std::move(l));
    ch.push_back(std::move(op));
    ch.push_back(std::move(r));
    auto res = std::make_unique<Internal>();
    res->rule_id = find_rule(nt_id, {nt_id, op_id, nt_id});
    res->children = std::move(ch);
    return res;
}
static bool run_pc_check(const vector<const node*>& premises, const node* conclusion, bool use_sequent){
    if(!conclusion || !is_prop_or_fol_formula(conclusion)) return false;
    for(const node* p:premises) if(!p || !is_prop_or_fol_formula(p)) return false;

    auto check_prop = [&](const node* prop){
        return use_sequent ? is_tautology_sequent(prop) : is_tautology_truth_table(prop);
    };

    if(premises.empty()){
        const node* uc = unwrap_p_only(conclusion);
        const auto* inc = dynamic_cast<const Internal*>(uc);
        if(inc && rule_table[inc->rule_id]->first.LHS == predef_id_of("PF")) return check_prop(conclusion);
        prop_abstraction abs = to_propositional_form(conclusion);
        return check_prop(abs.prop_ast.get());
    }

    size_t f_id = predef_id_of("F"), pf_id = predef_id_of("PF");
    size_t tand = sym_id_of("∧"), timp = sym_id_of("⇒");
    if(tand == INVALID_SYM || timp == INVALID_SYM) return false;

    bool all_pf = (rule_table[dynamic_cast<const Internal*>(unwrap_p_only(conclusion))->rule_id]->first.LHS == pf_id);
    for(const node* p:premises){
        if(rule_table[dynamic_cast<const Internal*>(unwrap_p_only(p))->rule_id]->first.LHS != pf_id) all_pf = false;
    }

    if(all_pf){
        u_pn conj = copy_ast(unwrap_p_only(premises[0]));
        for(size_t i=1; i<premises.size(); ++i)
            conj = make_bin_formula(pf_id, tand, std::move(conj), copy_ast(unwrap_p_only(premises[i])));
        u_pn imp = wrap_p_node(make_bin_formula(pf_id, timp, std::move(conj), copy_ast(unwrap_p_only(conclusion))), "PF");
        return check_prop(imp.get());
    }

    // Mix or pure FOL: convert any PF premises if needed via AST nodes matching F connectives.
    u_pn conj = copy_ast(unwrap_p_only(premises[0]));
    for(size_t i=1; i<premises.size(); ++i)
        conj = make_bin_formula(f_id, tand, std::move(conj), copy_ast(unwrap_p_only(premises[i])));
    u_pn imp = wrap_p_node(make_bin_formula(f_id, timp, std::move(conj), copy_ast(unwrap_p_only(conclusion))), "F");
    prop_abstraction abs = to_propositional_form(imp.get());
    return check_prop(abs.prop_ast.get());
}
bool rule_PC(const vector<const node*>& premises, const node* conclusion){
    return run_pc_check(premises, conclusion, false);
}
bool rule_PC1(const vector<const node*>& premises, const node* conclusion){
    return run_pc_check(premises, conclusion, false);
}
bool rule_PC2(const vector<const node*>& premises, const node* conclusion){
    return run_pc_check(premises, conclusion, true);
}

// ======================= ZFC Helper Predicates =======================

// ∀z ¬(z ∈ s)  OR  ¬∃z (z ∈ s)
static bool match_empty_set(const node* f, size_t s){
    size_t z = 0;
    const node *inner = nullptr, *neg_body = nullptr;
    if(decompose_quant(f, sym_id_of("∀"), z, neg_body)){
        if(z == s) return false;
        return decompose_unary(neg_body, sym_id_of("¬"), inner) && in_vars(inner, z, s);
    }
    if(decompose_unary(f, sym_id_of("¬"), inner)){
        if(decompose_quant(inner, sym_id_of("∃"), z, neg_body)){
            return z != s && in_vars(neg_body, z, s);
        }
    }
    return false;
}
// ∃a (a ∈ s)  OR  ¬∀a ¬(a ∈ s)
static bool match_nonempty_set(const node* f, size_t s){
    size_t a = 0;
    const node *body = nullptr, *inner = nullptr, *neg_body = nullptr;
    if(decompose_quant(f, sym_id_of("∃"), a, body)) return a != s && in_vars(body, a, s);
    if(decompose_unary(f, sym_id_of("¬"), inner) && decompose_quant(inner, sym_id_of("∀"), a, body)){
        return a != s && decompose_unary(body, sym_id_of("¬"), neg_body) && in_vars(neg_body, a, s);
    }
    return false;
}
// ∃z (z ∈ a ∧ z ∈ b) for some fresh z != a, b
static bool match_overlap(const node* f, size_t a, size_t b){
    size_t z = 0;
    const node *body = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(f, sym_id_of("∃"), z, body) || z == a || z == b) return false;
    if(!decompose_bin(body, sym_id_of("∧"), l, r)) return false;
    return (in_vars(l, z, a) && in_vars(r, z, b)) || (in_vars(l, z, b) && in_vars(r, z, a));
}
// ¬∃z (z ∈ a ∧ z ∈ b)  OR  ∀z ¬(z ∈ a ∧ z ∈ b)  OR  ∀z (z ∈ a ⇒ ¬(z ∈ b))  OR symmetric
static bool match_disjoint_sets(const node* f, size_t a, size_t b){
    const node *inner = nullptr, *body = nullptr, *l = nullptr, *r = nullptr;
    if(decompose_unary(f, sym_id_of("¬"), inner) && match_overlap(inner, a, b)) return true;

    size_t z = 0;
    if(!decompose_quant(f, sym_id_of("∀"), z, body) || z == a || z == b) return false;
    if(decompose_unary(body, sym_id_of("¬"), inner) && decompose_bin(inner, sym_id_of("∧"), l, r)){
        return (in_vars(l, z, a) && in_vars(r, z, b)) || (in_vars(l, z, b) && in_vars(r, z, a));
    }
    if(decompose_bin(body, sym_id_of("⇒"), l, r)){
        const node* nl = nullptr;
        if(in_vars(l, z, a) && decompose_unary(r, sym_id_of("¬"), nl) && in_vars(nl, z, b)) return true;
        if(in_vars(l, z, b) && decompose_unary(r, sym_id_of("¬"), nl) && in_vars(nl, z, a)) return true;
    }
    return false;
}
// ∀z (z ∈ sub ⇒ z ∈ sup) with z != sub, sup
static bool match_disjoint_var_term(const node* f, size_t a, const node* b_term){
    size_t z = 0;
    const node *body = nullptr, *inner = nullptr, *l = nullptr, *r = nullptr, *nl = nullptr;
    if(decompose_unary(f, sym_id_of("¬"), inner) && decompose_quant(inner, sym_id_of("∃"), z, body)){
        if(z == a || is_free_in_ast(z, b_term) || !decompose_bin(body, sym_id_of("∧"), l, r)) return false;
        return (in_vars(l, z, a) && in_var_exact_term(r, z, b_term)) ||
               (in_var_exact_term(l, z, b_term) && in_vars(r, z, a));
    }
    if(!decompose_quant(f, sym_id_of("∀"), z, body) || z == a || is_free_in_ast(z, b_term)) return false;
    if(decompose_unary(body, sym_id_of("¬"), inner) && decompose_bin(inner, sym_id_of("∧"), l, r)){
        return (in_vars(l, z, a) && in_var_exact_term(r, z, b_term)) ||
               (in_var_exact_term(l, z, b_term) && in_vars(r, z, a));
    }
    if(decompose_bin(body, sym_id_of("⇒"), l, r)){
        if(in_vars(l, z, a) && decompose_unary(r, sym_id_of("¬"), nl) && in_var_exact_term(nl, z, b_term)) return true;
        if(in_var_exact_term(l, z, b_term) && decompose_unary(r, sym_id_of("¬"), nl) && in_vars(nl, z, a)) return true;
    }
    return false;
}
// Check simultaneous capture-free renaming phi(ox, oy) -> target(nx, ny).
static bool match_phi_alpha_rec(const node* a, const node* b, size_t ox, size_t oy, size_t nx, size_t ny,
                                unordered_map<size_t, size_t>& binders, unordered_set<size_t>& macro_bound,
                                size_t depth){
    if(depth > 64 || !a || !b) return false;
    a = unwrap_term_chain(a);
    b = unwrap_term_chain(b);

    size_t va = 0, vb = 0;
    if(as_var(a, va) && as_var(b, vb)){
        if(va == ox && !binders.count(ox)){
            return vb == nx && !binders.count(nx) && !macro_bound.count(nx);
        }
        if(va == oy && !binders.count(oy)){
            return vb == ny && !binders.count(ny) && !macro_bound.count(ny);
        }
        if(va != vb) return false;
        if(!binders.count(va)){
            if(ox != nx && va == nx) return false;
            if(oy != ny && va == ny) return false;
        }
        return true;
    }

    const auto* la = dynamic_cast<const leaf*>(a);
    const auto* lb = dynamic_cast<const leaf*>(b);
    if(la || lb){
        if(!la || !lb || la->symbol_id != lb->symbol_id) return false;
        var_summary vs = analyze_variables(la);
        auto conflicts = [&](size_t old_v, size_t new_v){
            return old_v != new_v && (vs.explicit_free.count(old_v) || vs.implicit_free.count(old_v) ||
                                      vs.explicit_free.count(new_v) || vs.implicit_free.count(new_v));
        };
        return !conflicts(ox, nx) && !conflicts(oy, ny);
    }

    const auto* ia = dynamic_cast<const Internal*>(a);
    const auto* ib = dynamic_cast<const Internal*>(b);
    if(!ia || !ib || ia->rule_id != ib->rule_id || ia->children.size() != ib->children.size()) return false;

    size_t bva = 0, bvb = 0;
    if(is_binder_node(ia, bva) && is_binder_node(ib, bvb)){
        if(bva != bvb) return false;
        ++binders[bva];
        bool ok = match_phi_alpha_rec(ia->children[2].get(), ib->children[2].get(), ox, oy, nx, ny, binders, macro_bound, depth + 1);
        if(--binders[bva] == 0) binders.erase(bva);
        return ok;
    }

    vector<size_t> pushed;
    auto rit = rule_to_symbol.find(ia->rule_id);
    if(rit != rule_to_symbol.end()){
        auto vit = var_table.find(rit->second);
        if(vit != var_table.end()){
            auto m_bad = [&](size_t old_v, size_t new_v){
                return old_v != new_v && !binders.count(old_v) &&
                       (vit->second.explicit_free.count(old_v) || vit->second.implicit_free.count(old_v) ||
                        vit->second.explicit_free.count(new_v) || vit->second.implicit_free.count(new_v));
            };
            if(m_bad(ox, nx) || m_bad(oy, ny)) return false;
        }
        push_macro_bound(rit->second, macro_bound, pushed);
    }

    bool ok = true;
    for(size_t i=0; i<ia->children.size(); ++i){
        if(!match_phi_alpha_rec(ia->children[i].get(), ib->children[i].get(), ox, oy, nx, ny, binders, macro_bound, depth + 1)){
            ok = false;
            break;
        }
    }
    pop_macro_bound(macro_bound, pushed);
    return ok;
}
static bool match_phi_alpha(const node* phi, size_t ox, size_t oy, const node* target, size_t nx, size_t ny){
    if(ox == nx && oy == ny) return ast_equals(phi, target, true);
    unordered_map<size_t, size_t> binders;
    unordered_set<size_t> macro_bound;
    return match_phi_alpha_rec(phi, target, ox, oy, nx, ny, binders, macro_bound, 0);
}

// ======================= 9 ZFC Axioms & Schemas =======================

bool zfc_extension(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t z = 0;
    const node *l = nullptr, *r = nullptr;
    const node *eq_univ = nullptr, *eq_node = nullptr;
    if(decompose_bin(formula, sym_id_of("⇒"), l, r)){
        eq_univ = l;
        eq_node = r;
    }else if(decompose_bin(formula, sym_id_of("⇔"), l, r)){
        const node* dummy = nullptr;
        if(decompose_quant(l, sym_id_of("∀"), z, dummy)){ eq_univ = l; eq_node = r; }
        else{ eq_univ = r; eq_node = l; }
    }else return false;

    const node *zb = nullptr, *zl = nullptr, *zr = nullptr;
    if(!decompose_quant(eq_univ, sym_id_of("∀"), z, zb)) return false;
    if(!decompose_bin(zb, sym_id_of("⇔"), zl, zr)) return false;
    const node *t1 = nullptr, *t2 = nullptr;
    if(!in_var_term(zl, z, t1) || !in_var_term(zr, z, t2)) return false;
    if(is_free_in_ast(z, t1) || is_free_in_ast(z, t2)) return false;
    return eq_unordered_terms(eq_node, t1, t2);
}
bool zfc_regularity(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t a = 0, y = 0;
    const node *ante = nullptr, *conc = nullptr, *abody = nullptr, *neg_body = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), ante, conc)) return false;
    const node* t = nullptr;
    if(decompose_quant(ante, sym_id_of("∃"), a, abody)){
        if(!in_var_term(abody, a, t)) return false;
    }else if(decompose_unary(ante, sym_id_of("¬"), abody) && decompose_quant(abody, sym_id_of("∀"), a, neg_body)){
        const node* inner = nullptr;
        if(!decompose_unary(neg_body, sym_id_of("¬"), inner) || !in_var_term(inner, a, t)) return false;
    }else return false;
    if(is_free_in_ast(a, t)) return false;

    const node *eb = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decompose_quant(conc, sym_id_of("∃"), y, eb) || is_free_in_ast(y, t)) return false;
    if(!decompose_bin(eb, sym_id_of("∧"), c1, c2)) return false;
    return (in_var_exact_term(c1, y, t) && match_disjoint_var_term(c2, y, t)) ||
           (in_var_exact_term(c2, y, t) && match_disjoint_var_term(c1, y, t));
}

bool zfc_specification(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t B = 0, x = 0;
    const node *b2 = nullptr, *b3 = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(formula, sym_id_of("∃"), B, b2)) return false;
    if(!decompose_quant(b2, sym_id_of("∀"), x, b3) || B == x) return false;
    if(!decompose_bin(b3, sym_id_of("⇔"), l, r)) return false;

    const node* rhs = in_vars(l, x, B) ? r : (in_vars(r, x, B) ? l : nullptr);
    if(!rhs) return false;
    const node *c1 = nullptr, *c2 = nullptr;
    if(!decompose_bin(rhs, sym_id_of("∧"), c1, c2)) return false;
    const node *t_A = nullptr, *phi = nullptr;
    if(in_var_term(c1, x, t_A)){ phi = c2; }
    else if(in_var_term(c2, x, t_A)){ phi = c1; }
    else return false;
    return !is_free_in_ast(B, t_A) && !is_free_in_ast(x, t_A) && !is_free_in_ast(B, phi);
}

bool zfc_pairing(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t z = 0, w = 0;
    const node *b3 = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decompose_quant(formula, sym_id_of("∃"), z, b3)) return false;

    // Weak pairing: t1 ∈ z ∧ t2 ∈ z
    if(decompose_bin(b3, sym_id_of("∧"), c1, c2)){
        const node *l1 = nullptr, *r1 = nullptr, *l2 = nullptr, *r2 = nullptr;
        size_t z1 = 0, z2 = 0;
        if(decompose_in(c1, l1, r1) && decompose_in(c2, l2, r2) &&
           as_var(r1, z1) && z1 == z && as_var(r2, z2) && z2 == z &&
           !is_free_in_ast(z, l1) && !is_free_in_ast(z, l2))
            return true;
    }
    // Exact pairing: ∀w (w ∈ z ⇔ (w = t1 ∨ w = t2))
    const node *wb = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(b3, sym_id_of("∀"), w, wb) || z == w) return false;
    if(!decompose_bin(wb, sym_id_of("⇔"), l, r)) return false;
    const node* rhs = in_vars(l, w, z) ? r : (in_vars(r, w, z) ? l : nullptr);
    if(!rhs) return false;
    const node *d1 = nullptr, *d2 = nullptr, *t1 = nullptr, *t2 = nullptr;
    if(!decompose_bin(rhs, sym_id_of("∨"), d1, d2)) return false;
    if(!eq_with_var_extract(d1, w, t1) || !eq_with_var_extract(d2, w, t2)) return false;
    return !is_free_in_ast(w, t1) && !is_free_in_ast(z, t1) &&
           !is_free_in_ast(w, t2) && !is_free_in_ast(z, t2);
}
bool zfc_union(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t U = 0, x = 0, Y = 0;
    const node *b2 = nullptr, *b3 = nullptr, *b4 = nullptr;
    if(!decompose_quant(formula, sym_id_of("∃"), U, b2)) return false;

    // Exact union: ∀x (x ∈ U ⇔ ∃Y (Y ∈ t_F ∧ x ∈ Y))
    if(decompose_quant(b2, sym_id_of("∀"), x, b3) && U != x){
        const node *l = nullptr, *r = nullptr;
        if(decompose_bin(b3, sym_id_of("⇔"), l, r)){
            const node* rhs = in_vars(l, x, U) ? r : (in_vars(r, x, U) ? l : nullptr);
            if(rhs && decompose_quant(rhs, sym_id_of("∃"), Y, b4) && distinct_vars({U, x, Y})){
                const node *c1 = nullptr, *c2 = nullptr, *t_F = nullptr;
                if(decompose_bin(b4, sym_id_of("∧"), c1, c2)){
                    bool ok = false;
                    if(in_var_term(c1, Y, t_F) && in_vars(c2, x, Y)) ok = true;
                    else if(in_var_term(c2, Y, t_F) && in_vars(c1, x, Y)) ok = true;
                    if(ok && !is_free_in_ast(U, t_F) && !is_free_in_ast(x, t_F) && !is_free_in_ast(Y, t_F))
                        return true;
                }
            }
        }
    }

    // Weak union forms: ∀Y ∀x ((Y ∈ t_F ∧ x ∈ Y) ⇒ x ∈ U)  OR  ∀Y (Y ∈ t_F ⇒ ∀x (x ∈ Y ⇒ x ∈ U))
    size_t v1 = 0, v2 = 0;
    if(decompose_quant(b2, sym_id_of("∀"), v1, b3)){
        const node *l = nullptr, *r = nullptr;
        if(decompose_quant(b3, sym_id_of("∀"), v2, b4) && distinct_vars({U, v1, v2})){
            if(decompose_bin(b4, sym_id_of("⇒"), l, r)){
                const node *c1 = nullptr, *c2 = nullptr, *t_F = nullptr;
                if(decompose_bin(l, sym_id_of("∧"), c1, c2)){
                    auto check_uv = [&](size_t uY, size_t ux){
                        if(!in_vars(r, ux, U)) return false;
                        if(in_var_term(c1, uY, t_F) && in_vars(c2, ux, uY))
                            return !is_free_in_ast(U, t_F) && !is_free_in_ast(uY, t_F) && !is_free_in_ast(ux, t_F);
                        if(in_var_term(c2, uY, t_F) && in_vars(c1, ux, uY))
                            return !is_free_in_ast(U, t_F) && !is_free_in_ast(uY, t_F) && !is_free_in_ast(ux, t_F);
                        return false;
                    };
                    if(check_uv(v1, v2) || check_uv(v2, v1)) return true;
                }
            }
        }
        Y = v1;
        const node* t_F = nullptr;
        if(U != Y && decompose_bin(b3, sym_id_of("⇒"), l, r) && in_var_term(l, Y, t_F) &&
           !is_free_in_ast(U, t_F) && !is_free_in_ast(Y, t_F)){
            const node *xb = nullptr, *xl = nullptr, *xr = nullptr;
            if(decompose_quant(r, sym_id_of("∀"), x, xb) && distinct_vars({U, Y, x}) && !is_free_in_ast(x, t_F) &&
               decompose_bin(xb, sym_id_of("⇒"), xl, xr) && in_vars(xl, x, Y) && in_vars(xr, x, U))
                return true;
        }
    }
    return false;
}
bool zfc_power(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t P = 0, Y = 0;
    const node *b2 = nullptr, *b3 = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(formula, sym_id_of("∃"), P, b2)) return false;
    if(!decompose_quant(b2, sym_id_of("∀"), Y, b3) || P == Y) return false;

    const node* sub = nullptr;
    if(decompose_bin(b3, sym_id_of("⇔"), l, r)){
        sub = in_vars(l, Y, P) ? r : (in_vars(r, Y, P) ? l : nullptr);
    }else if(decompose_bin(b3, sym_id_of("⇒"), l, r)){
        if(in_vars(r, Y, P)) sub = l;
    }else return false;
    if(!sub) return false;

    size_t z = 0;
    const node *zb = nullptr, *sl = nullptr, *sr = nullptr, *t_X = nullptr;
    if(!decompose_quant(sub, sym_id_of("∀"), z, zb) || !distinct_vars({P, Y, z})) return false;
    if(!decompose_bin(zb, sym_id_of("⇒"), sl, sr) || !in_vars(sl, z, Y)) return false;
    if(!in_var_term(sr, z, t_X)) return false;
    return !is_free_in_ast(P, t_X) && !is_free_in_ast(Y, t_X) && !is_free_in_ast(z, t_X);
}

static bool match_infinity_base(const node* f, size_t I){
    size_t e = 0;
    const node *b = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decompose_quant(f, sym_id_of("∃"), e, b) || e == I) return false;
    if(!decompose_bin(b, sym_id_of("∧"), c1, c2)) return false;
    return (in_vars(c1, e, I) && match_empty_set(c2, e)) ||
           (in_vars(c2, e, I) && match_empty_set(c1, e));
}
static bool match_successor_rel(const node* f, size_t I, size_t x, size_t y){
    size_t w = 0;
    const node *wb = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(f, sym_id_of("∀"), w, wb) || !distinct_vars({I, x, y, w})) return false;
    if(!decompose_bin(wb, sym_id_of("⇔"), l, r)) return false;
    const node* rhs = in_vars(l, w, y) ? r : (in_vars(r, w, y) ? l : nullptr);
    if(!rhs) return false;

    if(eq_unordered_vars(rhs, w, x)) return true;// Zermelo singleton {x}
    const node *d1 = nullptr, *d2 = nullptr;
    if(!decompose_bin(rhs, sym_id_of("∨"), d1, d2)) return false;
    return (in_vars(d1, w, x) && eq_unordered_vars(d2, w, x)) ||
           (eq_unordered_vars(d1, w, x) && in_vars(d2, w, x));// von Neumann x ∪ {x}
}
static bool match_infinity_step(const node* f, size_t I){
    size_t x = 0, y = 0;
    const node *b = nullptr, *l = nullptr, *r = nullptr, *yb = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decompose_quant(f, sym_id_of("∀"), x, b) || x == I) return false;
    if(!decompose_bin(b, sym_id_of("⇒"), l, r) || !in_vars(l, x, I)) return false;
    if(!decompose_quant(r, sym_id_of("∃"), y, yb) || !distinct_vars({I, x, y})) return false;
    if(!decompose_bin(yb, sym_id_of("∧"), c1, c2)) return false;
    return (in_vars(c1, y, I) && match_successor_rel(c2, I, x, y)) ||
           (in_vars(c2, y, I) && match_successor_rel(c1, I, x, y));
}
bool zfc_infinity(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t I = 0;
    const node *b = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decompose_quant(formula, sym_id_of("∃"), I, b)) return false;
    if(!decompose_bin(b, sym_id_of("∧"), c1, c2)) return false;
    return (match_infinity_base(c1, I) && match_infinity_step(c2, I)) ||
           (match_infinity_base(c2, I) && match_infinity_step(c1, I));
}

// Helper for ∃!y φ(x, y)
static bool match_repl_exists_uniq(const node* f, size_t A, size_t y, size_t& out_z,
                                   const node*& out_phi, const node*& out_phi_z){
    const node* yb = nullptr;
    if(!decompose_quant(f, sym_id_of("∃"), y, yb)) return false;

    const node *c1 = nullptr, *c2 = nullptr;
    if(decompose_bin(yb, sym_id_of("∧"), c1, c2)){
        auto try_order = [&](const node* p_node, const node* uniq_node){
            size_t z = 0;
            const node *zb = nullptr, *zl = nullptr, *zr = nullptr;
            if(!decompose_quant(uniq_node, sym_id_of("∀"), z, zb) || z == A || z == y) return false;
            if(!decompose_bin(zb, sym_id_of("⇒"), zl, zr) || !eq_unordered_vars(zr, y, z)) return false;
            out_z = z; out_phi = p_node; out_phi_z = zl;
            return true;
        };
        if(try_order(c1, c2) || try_order(c2, c1)) return true;
    }

    // Also ∃y ∀z (φ(x, z) ⇔ z = y)
    size_t z = 0;
    const node *zb = nullptr, *l = nullptr, *r = nullptr;
    if(decompose_quant(yb, sym_id_of("∀"), z, zb) && z != A && z != y && decompose_bin(zb, sym_id_of("⇔"), l, r)){
        if(eq_unordered_vars(r, y, z)){ out_z = z; out_phi = nullptr; out_phi_z = l; return true; }
        if(eq_unordered_vars(l, y, z)){ out_z = z; out_phi = nullptr; out_phi_z = r; return true; }
    }
    return false;
}
static bool verify_repl_func(const node* func_f, bool allow_set_A, size_t A,
                             size_t cx, size_t cy, const node* cphi, bool forbid_A_free){
    if(forbid_A_free && is_free_in_ast(A, cphi)) return false;

    // Case 1: ∀x (x ∈ A ⇒ ∃!y φ(x, y))   [or ∀x ∃!y φ(x, y) if !allow_set_A / global]
    size_t x = 0;
    const node* xb = nullptr;
    if(decompose_quant(func_f, sym_id_of("∀"), x, xb) && x != A){
        const node *xl = nullptr, *xr = nullptr;
        const node* uniq_part = nullptr;
        if(allow_set_A && decompose_bin(xb, sym_id_of("⇒"), xl, xr) && in_vars(xl, x, A)) uniq_part = xr;
        else uniq_part = xb;

        // Peek existential variable inside uniq_part
        size_t y = 0, z = 0;
        const node *yb = nullptr, *phi1 = nullptr, *phi_z = nullptr;
        if(decompose_quant(uniq_part, sym_id_of("∃"), y, yb) && x != y && y != A){
            if(match_repl_exists_uniq(uniq_part, A, y, z, phi1, phi_z) && distinct_vars({A, x, y, z})){
                if(phi1 && !match_phi_alpha(cphi, cx, cy, phi1, x, y)) return false;
                if(match_phi_alpha(cphi, cx, cy, phi_z, x, z)) return true;
            }
        }
    }

    // Case 2: ∀x ∀y ∀z ((x ∈ A ∧ φ(x,y) ∧ φ(x,z)) ⇒ y = z), [x ∈ A ⇒ ...] or global without x ∈ A
    size_t y = 0, z = 0;
    const node *b1 = nullptr, *b2 = nullptr, *b3 = nullptr, *l = nullptr, *r = nullptr;
    if(decompose_quant(func_f, sym_id_of("∀"), x, b1) && x != A &&
       decompose_quant(b1, sym_id_of("∀"), y, b2) && x != y && y != A &&
       decompose_quant(b2, sym_id_of("∀"), z, b3) && distinct_vars({A, x, y, z})){
        const node* core_imp = b3;
        bool has_outer_xA = false;
        const node *gl = nullptr, *gr = nullptr;
        if(allow_set_A && decompose_bin(b3, sym_id_of("⇒"), gl, gr) && in_vars(gl, x, A)){
            has_outer_xA = true;
            core_imp = gr;
        }
        if(decompose_bin(core_imp, sym_id_of("⇒"), l, r) && eq_unordered_vars(r, y, z)){
            size_t tand = sym_id_of("∧");
            auto check_pair = [&](const node* pa, const node* pb){
                return (match_phi_alpha(cphi, cx, cy, pa, x, y) && match_phi_alpha(cphi, cx, cy, pb, x, z)) ||
                       (match_phi_alpha(cphi, cx, cy, pa, x, z) && match_phi_alpha(cphi, cx, cy, pb, x, y));
            };
            const node *p1 = nullptr, *p2 = nullptr;
            if(decompose_bin(l, tand, p1, p2)){
                if(check_pair(p1, p2)) return true;
                if(allow_set_A && !has_outer_xA){
                    const node *q1 = nullptr, *q2 = nullptr;
                    if(in_vars(p1, x, A) && decompose_bin(p2, tand, q1, q2) && check_pair(q1, q2)) return true;
                    if(in_vars(p2, x, A) && decompose_bin(p1, tand, q1, q2) && check_pair(q1, q2)) return true;
                    if(decompose_bin(p1, tand, q1, q2) && in_vars(q1, x, A) && check_pair(q2, p2)) return true;
                    if(decompose_bin(p2, tand, q1, q2) && in_vars(q2, x, A) && check_pair(p1, q1)) return true;
                }
            }
        }
    }
    return false;
}
static bool match_repl_conseq_free(const node* f, size_t& out_A, size_t& out_B, size_t& out_y, size_t& out_x, const node*& out_phi){
    const node *bb = nullptr, *yb = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(f, sym_id_of("∃"), out_B, bb)) return false;
    if(!decompose_quant(bb, sym_id_of("∀"), out_y, yb) || out_B == out_y) return false;
    if(!decompose_bin(yb, sym_id_of("⇔"), l, r)) return false;

    const node* rhs = in_vars(l, out_y, out_B) ? r : (in_vars(r, out_y, out_B) ? l : nullptr);
    if(!rhs) return false;
    const node *xb = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decompose_quant(rhs, sym_id_of("∃"), out_x, xb) || !distinct_vars({out_B, out_y, out_x})) return false;
    if(!decompose_bin(xb, sym_id_of("∧"), c1, c2)) return false;

    const node *t_A = nullptr;
    if(in_var_term(c1, out_x, t_A)){ out_phi = c2; }
    else if(in_var_term(c2, out_x, t_A)){ out_phi = c1; }
    else return false;
    if(!as_var(t_A, out_A) || !distinct_vars({out_A, out_B, out_y, out_x})) return false;
    return !is_free_in_ast(out_B, out_phi);
}
bool zfc_replacement(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t A = 0, B = 0, cx = 0, cy = 0;
    const node *l = nullptr, *r = nullptr, *cphi = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), l, r)) return false;
    if(!match_repl_conseq_free(r, A, B, cy, cx, cphi)) return false;
    return verify_repl_func(l, true, A, cx, cy, cphi, false) ||
           verify_repl_func(l, false, A, cx, cy, cphi, true);
}

static bool match_choice_nonempty_extract(const node* f, size_t& out_F){
    size_t X = 0;
    const node *b = nullptr, *l = nullptr, *r = nullptr, *t_F = nullptr;
    if(!decompose_quant(f, sym_id_of("∀"), X, b)) return false;
    if(!decompose_bin(b, sym_id_of("⇒"), l, r) || !in_var_term(l, X, t_F)) return false;
    if(!as_var(t_F, out_F) || X == out_F) return false;
    return match_nonempty_set(r, X);
}
static bool match_choice_disjoint(const node* f, size_t F){
    size_t X = 0, Y = 0;
    const node *b1 = nullptr, *b2 = nullptr, *l = nullptr, *r = nullptr;
    if(!decompose_quant(f, sym_id_of("∀"), X, b1) || X == F) return false;
    if(!decompose_quant(b1, sym_id_of("∀"), Y, b2) || X == Y || Y == F) return false;
    if(!decompose_bin(b2, sym_id_of("⇒"), l, r)) return false;

    // Pattern 1: (X ∈ F ∧ Y ∈ F) ⇒ (X ≠ Y ⇒ Disjoint(X, Y))
    const node *c1 = nullptr, *c2 = nullptr;
    if(decompose_bin(l, sym_id_of("∧"), c1, c2)){
        if((in_vars(c1, X, F) && in_vars(c2, Y, F)) || (in_vars(c1, Y, F) && in_vars(c2, X, F))){
            const node *rl = nullptr, *rr = nullptr;
            if(decompose_bin(r, sym_id_of("⇒"), rl, rr) && neq_unordered_vars(rl, X, Y) &&
               match_disjoint_sets(rr, X, Y))
                return true;
        }
    }

    vector<const node*> conj;
    flatten_conj(l, conj);
    if(conj.size() != 3) return false;

    bool has_XF = false, has_YF = false, has_neq = false, has_ov = false;
    for(const node* c:conj){
        if(!has_XF && in_vars(c, X, F)) has_XF = true;
        else if(!has_YF && in_vars(c, Y, F)) has_YF = true;
        else if(!has_neq && neq_unordered_vars(c, X, Y)) has_neq = true;
        else if(!has_ov && match_overlap(c, X, Y)) has_ov = true;
    }
    if(has_XF && has_YF && has_neq && match_disjoint_sets(r, X, Y)) return true;
    if(has_XF && has_YF && has_ov && eq_unordered_vars(r, X, Y)) return true;
    return false;
}
static bool match_in_both(const node* f, size_t elem, size_t set1, size_t set2){
    const node *c1 = nullptr, *c2 = nullptr;
    if(!decompose_bin(f, sym_id_of("∧"), c1, c2)) return false;
    return (in_vars(c1, elem, set1) && in_vars(c2, elem, set2)) ||
           (in_vars(c1, elem, set2) && in_vars(c2, elem, set1));
}
static bool match_choice_conseq_main(const node* f, size_t F, size_t C){
    size_t X = 0, c = 0, d = 0;
    const node *xb = nullptr, *l = nullptr, *r = nullptr, *cb = nullptr;
    if(!decompose_quant(f, sym_id_of("∀"), X, xb) || !distinct_vars({F, C, X})) return false;
    if(!decompose_bin(xb, sym_id_of("⇒"), l, r) || !in_vars(l, X, F)) return false;
    if(!decompose_quant(r, sym_id_of("∃"), c, cb) || !distinct_vars({F, C, X, c})) return false;

    // Variant A: ∃c ∀d ((d ∈ X ∧ d ∈ C) ⇔ d = c)
    const node *db = nullptr, *dl = nullptr, *dr = nullptr;
    if(decompose_quant(cb, sym_id_of("∀"), d, db) && distinct_vars({F, C, X, c, d}) &&
       decompose_bin(db, sym_id_of("⇔"), dl, dr)){
        if((match_in_both(dl, d, X, C) && eq_unordered_vars(dr, c, d)) ||
           (match_in_both(dr, d, X, C) && eq_unordered_vars(dl, c, d)))
            return true;
    }

    // Variant B: flattened conjuncts containing c ∈ X, c ∈ C, and ∀d ((d ∈ X ∧ d ∈ C) ⇒ d = c)
    vector<const node*> conj;
    flatten_conj(cb, conj);
    if(conj.size() != 2 && conj.size() != 3) return false;
    bool has_cX = false, has_cC = false, has_both = false, has_uniq = false;
    for(const node* cj:conj){
        if(!has_cX && in_vars(cj, c, X)) has_cX = true;
        else if(!has_cC && in_vars(cj, c, C)) has_cC = true;
        else if(!has_both && match_in_both(cj, c, X, C)) has_both = true;
        else if(!has_uniq && decompose_quant(cj, sym_id_of("∀"), d, db) && distinct_vars({F, C, X, c, d}) &&
                decompose_bin(db, sym_id_of("⇒"), dl, dr) && match_in_both(dl, d, X, C) &&
                eq_unordered_vars(dr, c, d))
            has_uniq = true;
    }
    return has_uniq && (has_both || (has_cX && has_cC));
}
static bool match_choice_subset_union(const node* f, size_t F, size_t C){
    size_t u = 0, X = 0;
    const node *ub = nullptr, *l = nullptr, *r = nullptr, *xb = nullptr, *b1 = nullptr, *b2 = nullptr;
    if(!decompose_quant(f, sym_id_of("∀"), u, ub) || !distinct_vars({F, C, u})) return false;
    if(!decompose_bin(ub, sym_id_of("⇒"), l, r) || !in_vars(l, u, C)) return false;
    if(!decompose_quant(r, sym_id_of("∃"), X, xb) || !distinct_vars({F, C, u, X})) return false;
    if(!decompose_bin(xb, sym_id_of("∧"), b1, b2)) return false;
    return (in_vars(b1, X, F) && in_vars(b2, u, X)) || (in_vars(b1, u, X) && in_vars(b2, X, F));
}
bool zfc_choice(const node* formula){
    if(!formula || !is_fol_formula(formula)) return false;
    size_t F = 0, C = 0;
    const node *ante = nullptr, *conc = nullptr, *a1 = nullptr, *a2 = nullptr, *cb = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), ante, conc)) return false;
    if(!decompose_bin(ante, sym_id_of("∧"), a1, a2)) return false;
    if(match_choice_nonempty_extract(a1, F)){
        if(!match_choice_disjoint(a2, F)) return false;
    }else if(match_choice_nonempty_extract(a2, F)){
        if(!match_choice_disjoint(a1, F)) return false;
    }else return false;

    if(!decompose_quant(conc, sym_id_of("∃"), C, cb) || C == F) return false;
    if(match_choice_conseq_main(cb, F, C)) return true;

    const node *c1 = nullptr, *c2 = nullptr;
    if(decompose_bin(cb, sym_id_of("∧"), c1, c2)){
        return (match_choice_conseq_main(c1, F, C) && match_choice_subset_union(c2, F, C)) ||
               (match_choice_conseq_main(c2, F, C) && match_choice_subset_union(c1, F, C));
    }
    return false;
}

// ======================= Peano Arithmetic Axioms =======================

static bool is_zero_const(const node* n){
    size_t zero_id = sym_id_of("0");
    if(zero_id == INVALID_SYM) return false;// Shouldn't this throw error because it is unexpected?
    const node* u = unwrap_term_chain(n);
    if(const auto* lf = dynamic_cast<const leaf*>(u)) return lf->symbol_id == zero_id;
    const auto* in = dynamic_cast<const Internal*>(u);
    if(in && in->children.size() == 1){
        if(const auto* lf = dynamic_cast<const leaf*>(in->children[0].get())) return lf->symbol_id == zero_id;
    }
    return false;
}

static bool decompose_succ(const node* n, const node*& out_arg){
    size_t s_id = sym_id_of("S");
    if(s_id == INVALID_SYM) return false;
    const node* u = unwrap_term_chain(n);
    const auto* in = dynamic_cast<const Internal*>(u);
    if(!in || in->children.size() != 2) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || op->symbol_id != s_id) return false;
    out_arg = in->children[1].get();
    return true;
}

bool pa_1(const node* formula){
    if(current_theory != FormalTheory::PA || !formula || !is_fol_formula(formula)) return false;
    const node *eq_n = nullptr, *l = nullptr, *r = nullptr, *arg = nullptr;
    if(!decompose_unary(formula, sym_id_of("¬"), eq_n)) return false;
    if(!decompose_eq(eq_n, l, r)) return false;
    return (decompose_succ(l, arg) && is_zero_const(r)) || (decompose_succ(r, arg) && is_zero_const(l));
}

bool pa_2(const node* formula){
    if(current_theory != FormalTheory::PA || !formula || !is_fol_formula(formula)) return false;
    const node *ante = nullptr, *conc = nullptr, *sl = nullptr, *sr = nullptr, *t1 = nullptr, *t2 = nullptr;
    if(!decompose_bin(formula, sym_id_of("⇒"), ante, conc)) return false;
    if(!decompose_eq(ante, sl, sr)) return false;
    if(!decompose_succ(sl, t1) || !decompose_succ(sr, t2)) return false;
    return eq_unordered_terms(conc, t1, t2);
}

bool pa_ind(const node* formula){
    if(current_theory != FormalTheory::PA || !formula || !is_fol_formula(formula)) return false;
    size_t zero_id = sym_id_of("0"), s_id = sym_id_of("S");
    if(zero_id == INVALID_SYM || s_id == INVALID_SYM) return false;

    const node* cur = formula;
    size_t pv = 0;
    const node* next = nullptr;
    while(decompose_quant(cur, sym_id_of("∀"), pv, next)){
        const node *al = nullptr, *ar = nullptr;
        if(decompose_bin(cur, sym_id_of("⇒"), al, ar)) break;
        cur = next;
    }

    const node *ante = nullptr, *conc = nullptr;
    if(!decompose_bin(cur, sym_id_of("⇒"), ante, conc)) return false;
    size_t x = 0;
    const node* phi_x = nullptr;
    if(!decompose_quant(conc, sym_id_of("∀"), x, phi_x)) return false;

    const node *c1 = nullptr, *c2 = nullptr;
    if(!decompose_bin(ante, sym_id_of("∧"), c1, c2)) return false;

    size_t t_id = predef_id_of("T"), v_id = predef_id_of("V");
    auto mk_var_term = [&](size_t vid){
        vu_pn vc; auto lf = std::make_unique<leaf>(); lf->symbol_id = vid; vc.push_back(std::move(lf));
        auto vn = std::make_unique<Internal>(); vn->rule_id = find_rule(v_id, {vid}); vn->children = std::move(vc);
        vu_pn tc; tc.push_back(std::move(vn));
        auto tn = std::make_unique<Internal>(); tn->rule_id = find_rule(t_id, {v_id}); tn->children = std::move(tc);
        return tn;
    };
    auto mk_zero_term = [&](){
        vu_pn zc; auto lf = std::make_unique<leaf>(); lf->symbol_id = zero_id; zc.push_back(std::move(lf));
        auto zn = std::make_unique<Internal>(); zn->rule_id = find_rule(t_id, {zero_id}); zn->children = std::move(zc);
        return zn;
    };
    auto mk_succ_term = [&](u_pn inner){
        vu_pn sc; auto lf = std::make_unique<leaf>(); lf->symbol_id = s_id; lf->space = 0; sc.push_back(std::move(lf));
        sc.push_back(std::move(inner));
        auto sn = std::make_unique<Internal>(); sn->rule_id = find_rule(t_id, {s_id, t_id}); sn->children = std::move(sc);
        return sn;
    };

    auto check_pair = [&](const node* base_case, const node* step_case){
        u_pn z_term = mk_zero_term();
        subst_result base_sub = substitute_term_for_var(phi_x, x, z_term.get(), 0);
        if(base_sub.satisfiability_changed || !ast_equals(unwrap_f(base_sub.ast.get()), unwrap_f(base_case), true))
            return false;

        size_t y = 0;
        const node* step_imp = nullptr;
        if(!decompose_quant(step_case, sym_id_of("∀"), y, step_imp)) return false;
        const node *sl = nullptr, *sr = nullptr;
        if(!decompose_bin(step_imp, sym_id_of("⇒"), sl, sr)) return false;

        if(y != x){
            var_summary vs = analyze_variables(phi_x);
            if(vs.explicit_free.count(y) || vs.implicit_free.count(y)) return false;
        }

        u_pn y_term = mk_var_term(y);
        subst_result lhs_sub = substitute_term_for_var(phi_x, x, y_term.get(), 0);
        if(lhs_sub.satisfiability_changed || !ast_equals(unwrap_f(lhs_sub.ast.get()), unwrap_f(sl), true))
            return false;

        u_pn sy_term = mk_succ_term(mk_var_term(y));
        subst_result rhs_sub = substitute_term_for_var(phi_x, x, sy_term.get(), 0);
        return !rhs_sub.satisfiability_changed && ast_equals(unwrap_f(rhs_sub.ast.get()), unwrap_f(sr), true);
    };

    return check_pair(c1, c2) || check_pair(c2, c1);
}

// ======================= Dispatchers =======================

bool check_logical_axiom(const string& name, const node* formula){
    if(name == "E1") return axiom_E1(formula);
    if(name == "E2") return axiom_E2(formula);
    if(name == "E3") return axiom_E3(formula);
    if(name == "Q1") return axiom_Q1(formula);
    if(name == "Q2") return axiom_Q2(formula);
    throw runtime_error("Unknown logical axiom: " + name);
}

bool check_zfc_axiom(const string& name, const node* formula){
    if(current_theory != FormalTheory::ZFC)
        throw runtime_error("ZFC axiom '" + name + "' is not available in " + theory_to_string(current_theory) + " theory");
    if(name == "extension") return zfc_extension(formula);
    if(name == "regularity") return zfc_regularity(formula);
    if(name == "specification") return zfc_specification(formula);
    if(name == "pairing") return zfc_pairing(formula);
    if(name == "union") return zfc_union(formula);
    if(name == "power") return zfc_power(formula);
    if(name == "infinity") return zfc_infinity(formula);
    if(name == "replacement") return zfc_replacement(formula);
    if(name == "choice") return zfc_choice(formula);
    throw runtime_error("Unknown ZFC axiom: " + name);
}

bool check_pa_axiom(const string& name, const node* formula){
    if(current_theory != FormalTheory::PA)
        throw runtime_error("PA axiom '" + name + "' is not available in " + theory_to_string(current_theory) + " theory");
    if(name == "PA1") return pa_1(formula);
    if(name == "PA2") return pa_2(formula);
    if(name == "PA_ind") return pa_ind(formula);
    throw runtime_error("Unknown PA axiom: " + name);
}

bool check_axiom(const string& name, const node* formula){
    if(name == "E1" || name == "E2" || name == "E3" || name == "Q1" || name == "Q2")
        return check_logical_axiom(name, formula);
    if(name == "extension" || name == "regularity" || name == "specification" || name == "pairing" ||
       name == "union" || name == "power" || name == "infinity" || name == "replacement" || name == "choice")
        return check_zfc_axiom(name, formula);
    if(name == "PA1" || name == "PA2" || name == "PA_ind")
        return check_pa_axiom(name, formula);
    throw runtime_error("Unknown axiom: " + name);
}

bool check_inference_rule(const string& name, const vector<const node*>& premises,
                          const node* conclusion, const u_ss_t& assumed_vars){
    if(name == "QR1") return rule_QR1(premises, conclusion, assumed_vars);
    if(name == "QR2") return rule_QR2(premises, conclusion, assumed_vars);
    if(name == "PC" || name == "PC1") return rule_PC(premises, conclusion);
    if(name == "PC2") return rule_PC2(premises, conclusion);
    throw runtime_error("Unknown inference rule: " + name);
}

bool matches_any_axiom(const node* formula){
    if(axiom_E1(formula) || axiom_E2(formula) || axiom_E3(formula) || axiom_Q1(formula) || axiom_Q2(formula))
        return true;
    if(current_theory == FormalTheory::ZFC){
        return zfc_extension(formula) || zfc_regularity(formula) || zfc_specification(formula) ||
               zfc_pairing(formula) || zfc_union(formula) || zfc_power(formula) ||
               zfc_infinity(formula) || zfc_replacement(formula) || zfc_choice(formula);
    }
    if(current_theory == FormalTheory::PA){
        return pa_1(formula) || pa_2(formula) || pa_ind(formula);
    }
    return false;
}
