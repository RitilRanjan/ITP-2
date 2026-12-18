#include "GraphSearch.h"
#include <chrono>
#include <stdexcept>

namespace{

struct SearchStopped : public std::exception{
    string msg;
    explicit SearchStopped(string m) : msg(std::move(m)){}
    const char* what() const noexcept override { return msg.c_str(); }
};

struct SearchBudget{
    std::chrono::steady_clock::time_point t0;
    double time_limit_sec;
    size_t space_limit;
    size_t count = 0;

    double elapsed() const{
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    }

    void check_time() const{
        if(elapsed() > time_limit_sec)
            throw SearchStopped("time limit reached");
    }

    void check_space(size_t current){
        if(current > count) count = current;
        if(current > space_limit)
            throw SearchStopped("space limit reached");
    }

    void tick(size_t current){
        check_time();
        check_space(current);
    }
};

static size_t sym_of_gs(const string& name){
    auto it = symbol_map.find(name);
    return (it == symbol_map.end()) ? static_cast<size_t>(-1) : it->second;
}

static size_t find_rule_gs(size_t lhs, const vs_t& rhs){
    production_rule key(lhs, rhs, 0.0f);
    auto it = rule_map.lower_bound(key);
    if(it != rule_map.end() && it->first.LHS == lhs && it->first.RHS == rhs) return it->second;
    for(size_t i=0; i<rule_table.size(); ++i){
        if(rule_table[i]->first.LHS == lhs && rule_table[i]->first.RHS == rhs) return i;
    }
    throw runtime_error("Missing production rule in GraphSearch");
}

static const node* unwrap_p_gs(const node* n){
    size_t p_id = pre_defined_map.at("P");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == p_id)
            n = in->children[0].get();
        else break;
    }
    return n;
}

static const node* unwrap_f_gs(const node* n){
    n = unwrap_p_gs(n);
    size_t f_id = pre_defined_map.at("F");
    size_t lp = sym_of_gs("("), rp = sym_of_gs(")");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 3 && rule_table[in->rule_id]->first.LHS == f_id){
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

static u_pn mk_leaf_gs(size_t id, size_t sp = 0){
    auto lf = std::make_unique<leaf>();
    lf->symbol_id = id;
    lf->space = sp;
    return lf;
}

static u_pn mk_int_gs(size_t rid, vu_pn ch){
    auto in = std::make_unique<Internal>();
    in->rule_id = rid;
    in->children = std::move(ch);
    return in;
}

static u_pn wrap_p_gs(u_pn inner, const string& child_nt){
    size_t p_id = pre_defined_map.at("P"), c_id = pre_defined_map.at(child_nt);
    if(const auto* in = dynamic_cast<const Internal*>(inner.get())){
        if(rule_table[in->rule_id]->first.LHS == p_id) return inner;
    }
    vu_pn ch;
    ch.push_back(std::move(inner));
    return mk_int_gs(find_rule_gs(p_id, {c_id}), std::move(ch));
}

static bool needs_f_parens_gs(const node* n){
    const auto* in = dynamic_cast<const Internal*>(unwrap_p_gs(n));
    if(!in || in->children.size() != 3) return false;
    const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
    const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
    if(l0 && l2 && l0->symbol_id == sym_of_gs("(") && l2->symbol_id == sym_of_gs(")")) return false;
    if(l0 && (l0->symbol_id == sym_of_gs("∀") || l0->symbol_id == sym_of_gs("∃"))) return true;
    const auto* l1 = dynamic_cast<const leaf*>(in->children[1].get());
    return l1 && (l1->symbol_id == sym_of_gs("∧") || l1->symbol_id == sym_of_gs("∨") ||
                  l1->symbol_id == sym_of_gs("⇒") || l1->symbol_id == sym_of_gs("⇔") ||
                  l1->symbol_id == sym_of_gs("=") || l1->symbol_id == sym_of_gs("∈"));
}

static u_pn wrap_f_paren_gs(u_pn f){
    size_t f_id = pre_defined_map.at("F"), lp = sym_of_gs("("), rp = sym_of_gs(")");
    vu_pn ch;
    ch.push_back(mk_leaf_gs(lp, 0));
    ch.push_back(std::move(f));
    ch.push_back(mk_leaf_gs(rp, 0));
    return mk_int_gs(find_rule_gs(f_id, {lp, f_id, rp}), std::move(ch));
}

static u_pn mk_t_var_gs(size_t var_id){
    size_t t_id = pre_defined_map.at("T"), v_id = pre_defined_map.at("V");
    vu_pn vch; vch.push_back(mk_leaf_gs(var_id, 0));
    u_pn vn = mk_int_gs(find_rule_gs(v_id, {var_id}), std::move(vch));
    vu_pn tch; tch.push_back(std::move(vn));
    return mk_int_gs(find_rule_gs(t_id, {v_id}), std::move(tch));
}

static u_pn mk_neg_f_gs(const node* inner){
    size_t f_id = pre_defined_map.at("F"), neg_id = sym_of_gs("¬");
    u_pn c = copy_ast(unwrap_p_gs(inner));
    if(needs_f_parens_gs(c.get())) c = wrap_f_paren_gs(std::move(c));
    vu_pn ch; ch.push_back(mk_leaf_gs(neg_id, 0)); ch.push_back(std::move(c));
    return wrap_p_gs(mk_int_gs(find_rule_gs(f_id, {neg_id, f_id}), std::move(ch)), "F");
}

static u_pn mk_bin_f_gs(const node* l_raw, size_t op_id, const node* r_raw){
    size_t f_id = pre_defined_map.at("F");
    u_pn l = copy_ast(unwrap_p_gs(l_raw));
    u_pn r = copy_ast(unwrap_p_gs(r_raw));
    if(needs_f_parens_gs(l.get())) l = wrap_f_paren_gs(std::move(l));
    if(needs_f_parens_gs(r.get())) r = wrap_f_paren_gs(std::move(r));
    vu_pn ch;
    ch.push_back(std::move(l));
    ch.push_back(mk_leaf_gs(op_id, 0));
    ch.push_back(std::move(r));
    return wrap_p_gs(mk_int_gs(find_rule_gs(f_id, {f_id, op_id, f_id}), std::move(ch)), "F");
}

static u_pn mk_quant_f_gs(size_t q_id, size_t var_id, const node* body_raw){
    size_t f_id = pre_defined_map.at("F"), v_id = pre_defined_map.at("V");
    u_pn b = copy_ast(unwrap_p_gs(body_raw));
    if(needs_f_parens_gs(b.get())) b = wrap_f_paren_gs(std::move(b));
    vu_pn vch; vch.push_back(mk_leaf_gs(var_id, 0));
    u_pn vn = mk_int_gs(find_rule_gs(v_id, {var_id}), std::move(vch));
    vu_pn ch; ch.push_back(mk_leaf_gs(q_id, 0)); ch.push_back(std::move(vn)); ch.push_back(std::move(b));
    return wrap_p_gs(mk_int_gs(find_rule_gs(f_id, {q_id, v_id, f_id}), std::move(ch)), "F");
}

static u_pn mk_rel_t_gs(size_t op_id, const node* tl, const node* tr){
    size_t f_id = pre_defined_map.at("F"), t_id = pre_defined_map.at("T");
    size_t p_id = pre_defined_map.at("P");
    auto unwrap_t = [&](const node* n){
        while(const auto* in = dynamic_cast<const Internal*>(n)){
            if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == p_id) n = in->children[0].get();
            else break;
        }
        return copy_ast(n);
    };
    vu_pn ch;
    ch.push_back(unwrap_t(tl));
    ch.push_back(mk_leaf_gs(op_id, 0));
    ch.push_back(unwrap_t(tr));
    return wrap_p_gs(mk_int_gs(find_rule_gs(f_id, {t_id, op_id, t_id}), std::move(ch)), "F");
}

static bool decomp_bin_gs(const node* n, size_t op_id, const node*& l, const node*& r){
    if(op_id == static_cast<size_t>(-1)) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f_gs(n));
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
    if(!op || op->symbol_id != op_id) return false;
    l = in->children[0].get(); r = in->children[2].get();
    return true;
}

static bool decomp_un_gs(const node* n, size_t op_id, const node*& c){
    if(op_id == static_cast<size_t>(-1)) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f_gs(n));
    if(!in || in->children.size() != 2) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || op->symbol_id != op_id) return false;
    c = in->children[1].get();
    return true;
}

static bool decomp_quant_gs(const node* n, size_t q_id, size_t& out_v, const node*& body){
    if(q_id == static_cast<size_t>(-1)) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f_gs(n));
    if(!in || in->children.size() != 3) return false;
    const auto* q = dynamic_cast<const leaf*>(in->children[0].get());
    if(!q || q->symbol_id != q_id) return false;
    const node* vn = in->children[1].get();
    while(const auto* vin = dynamic_cast<const Internal*>(vn)){
        if(vin->children.size() != 1) return false;
        vn = vin->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(vn);
    if(!lf) return false;
    out_v = lf->symbol_id;
    body = in->children[2].get();
    return true;
}

struct RuleTemplate{
    size_t rule_id;
    vs_t slot_nts;// non-terminal symbol id at each RHS child (`T`, `U`, `V`, `F`), or INVALID_SYM if fixed terminal leaf
    vector<size_t> var_child_idxs;
    vector<size_t> term_child_idxs;
    vector<size_t> form_child_idxs;
};

struct SearchVocab{
    vector<size_t> vars;
    vector<size_t> zero_term_rules;
    vector<size_t> zero_form_rules;
    vector<RuleTemplate> term_ops;
    vector<RuleTemplate> rel_ops;
    vector<u_pn> seed_terms;
    vector<u_pn> seed_atoms;
    bool use_mem = false;
    bool use_bot = false;
};

static bool is_free_in_gs(size_t v, const node* root){
    var_summary vs = analyze_variables(root);
    return vs.explicit_free.count(v) > 0 || vs.implicit_free.count(v) > 0;
}

static bool is_builtin_chain_or_core_f(size_t rid){
    const production_rule& pr = rule_table[rid]->first;
    size_t lp = sym_of_gs("("), rp = sym_of_gs(")");
    size_t neg = sym_of_gs("¬"), dis = sym_of_gs("∨"), con = sym_of_gs("∧");
    size_t imp = sym_of_gs("⇒"), iff = sym_of_gs("⇔"), fa = sym_of_gs("∀"), ex = sym_of_gs("∃");
    size_t eq = sym_of_gs("="), mem = sym_of_gs("∈"), top = sym_of_gs("⊤"), bot = sym_of_gs("⊥");
    size_t f_id = pre_defined_map.at("F");
    if(pr.LHS != f_id) return false;
    if(pr.RHS.size() == 1 && (pr.RHS[0] == top || pr.RHS[0] == bot)) return true;
    if(pr.RHS.size() == 2 && pr.RHS[0] == neg) return true;
    if(pr.RHS.size() == 3){
        if(pr.RHS[0] == lp && pr.RHS[2] == rp) return true;
        if(pr.RHS[0] == fa || pr.RHS[0] == ex) return true;
        size_t op = pr.RHS[1];
        if(op == dis || op == con || op == imp || op == iff || op == eq || op == mem) return true;
    }
    return false;
}

static bool is_builtin_chain_or_core_t(size_t rid){
    const production_rule& pr = rule_table[rid]->first;
    size_t lp = sym_of_gs("("), rp = sym_of_gs(")"), eps = sym_of_gs("ε"), io = sym_of_gs("ι");
    size_t t_id = pre_defined_map.at("T"), u_id = pre_defined_map.at("U"), v_id = pre_defined_map.at("V");
    if(pr.LHS == t_id){
        if(pr.RHS.size() == 1 && (pr.RHS[0] == v_id || pr.RHS[0] == u_id)) return true;
        if(pr.RHS.size() == 3 && pr.RHS[0] == lp && pr.RHS[2] == rp) return true;
        if(pr.RHS.size() == 3 && (pr.RHS[0] == eps || pr.RHS[0] == io)) return true;
    }
    return false;
}

static SearchVocab extract_vocab_gs(const node* goal_ast, const vector<const node*>& initial_proven){
    SearchVocab v;
    unordered_set<size_t> seen_vars, seen_zt, seen_zf, seen_t_ops, seen_r_ops;
    unordered_set<string> seen_st, seen_sa;
    size_t invalid = static_cast<size_t>(-1);
    size_t t_id = pre_defined_map.at("T"), u_id = pre_defined_map.at("U");
    size_t v_id = pre_defined_map.at("V"), f_id = pre_defined_map.at("F");
    size_t mem_id = sym_of_gs("∈"), bot_id = sym_of_gs("⊥"), top_id = sym_of_gs("⊤");

    auto add_var = [&](size_t sid){
        if(sid < symbol_table.size() && (symbol_table[sid].type == stype::nv || symbol_table[sid].type == stype::av)){
            if(seen_vars.insert(sid).second) v.vars.push_back(sid);
        }
    };

    auto record_rule_op = [&](size_t rid){
        if(rid >= rule_table.size() || rule_table[rid] == rule_map.end()) return;
        const production_rule& pr = rule_table[rid]->first;
        if(pr.LHS != t_id && pr.LHS != u_id && pr.LHS != f_id) return;
        if((pr.LHS == u_id || pr.LHS == t_id) && pr.RHS.size() == 1 &&
           (symbol_table[pr.RHS[0]].type == stype::tm ||
            symbol_table[pr.RHS[0]].type == stype::ts ||
            symbol_table[pr.RHS[0]].type == stype::c)){
            // 0-ary term / term schema / constant symbol (U -> sym or T -> 0)
            if(seen_zt.insert(rid).second) v.zero_term_rules.push_back(rid);
            return;
        }
        if(pr.LHS == f_id && pr.RHS.size() == 1 && !is_builtin_chain_or_core_f(rid)){
            if(seen_zf.insert(rid).second) v.zero_form_rules.push_back(rid);
            return;
        }
        if(pr.LHS == f_id && is_builtin_chain_or_core_f(rid)) return;
        if((pr.LHS == t_id || pr.LHS == u_id) && is_builtin_chain_or_core_t(rid)) return;

        RuleTemplate rt;
        rt.rule_id = rid;
        for(size_t idx = 0; idx < pr.RHS.size(); ++idx){
            size_t s = pr.RHS[idx];
            if(s == t_id || s == u_id){ rt.slot_nts.push_back(s); rt.term_child_idxs.push_back(idx); }
            else if(s == v_id){ rt.slot_nts.push_back(s); rt.var_child_idxs.push_back(idx); }
            else if(s == f_id){ rt.slot_nts.push_back(s); rt.form_child_idxs.push_back(idx); }
            else rt.slot_nts.push_back(invalid);
        }
        // Handle term rules with T/U slots (and no recursive formula slots to keep search tractable)
        if((pr.LHS == t_id || pr.LHS == u_id) && rt.form_child_idxs.empty()){
            if(seen_t_ops.insert(rid).second) v.term_ops.push_back(std::move(rt));
        }else if(pr.LHS == f_id && rt.form_child_idxs.empty() &&
                 (!rt.term_child_idxs.empty() || !rt.var_child_idxs.empty())){
            if(seen_r_ops.insert(rid).second) v.rel_ops.push_back(std::move(rt));
        }
    };

    auto walk = [&](auto& self, const node* cur, size_t encloser_lhs) -> void{
        if(!cur) return;
        if(const auto* lf = dynamic_cast<const leaf*>(cur)){
            if(lf->symbol_id == mem_id) v.use_mem = true;
            if(lf->symbol_id == bot_id || lf->symbol_id == top_id) v.use_bot = true;
            add_var(lf->symbol_id);
            return;
        }
        const auto* in = dynamic_cast<const Internal*>(cur);
        if(!in) return;
        const production_rule& pr = rule_table[in->rule_id]->first;
        record_rule_op(in->rule_id);

        // Seed exact subterms/atomic formulas directly present in goal/premises
        if(pr.LHS == t_id || pr.LHS == u_id){
            u_pn tc = (pr.LHS == u_id) ? [&]{
                vu_pn ch; ch.push_back(copy_ast(cur));
                return mk_int_gs(find_rule_gs(t_id, {u_id}), std::move(ch));
            }() : copy_ast(cur);
            string tk = pretty_print_colored(tc.get(), false);
            if(seen_st.insert(tk).second) v.seed_terms.push_back(std::move(tc));
        }else if(pr.LHS == f_id && is_builtin_chain_or_core_f(in->rule_id)){
            const node *unused1 = nullptr, *unused2 = nullptr;
            size_t dummy = 0;
            bool is_compound = decomp_bin_gs(cur, sym_of_gs("∧"), unused1, unused2) ||
                               decomp_bin_gs(cur, sym_of_gs("∨"), unused1, unused2) ||
                               decomp_bin_gs(cur, sym_of_gs("⇒"), unused1, unused2) ||
                               decomp_bin_gs(cur, sym_of_gs("⇔"), unused1, unused2) ||
                               decomp_un_gs(cur, sym_of_gs("¬"), unused1) ||
                               decomp_quant_gs(cur, sym_of_gs("∀"), dummy, unused1) ||
                               decomp_quant_gs(cur, sym_of_gs("∃"), dummy, unused1);
            if(!is_compound){
                const auto* l0 = (!in->children.empty()) ? dynamic_cast<const leaf*>(in->children[0].get()) : nullptr;
                const auto* l2 = (in->children.size() == 3) ? dynamic_cast<const leaf*>(in->children[2].get()) : nullptr;
                bool is_paren = (l0 && l2 && l0->symbol_id == sym_of_gs("(") && l2->symbol_id == sym_of_gs(")"));
                if(!is_paren){
                    u_pn fc = wrap_p_gs(copy_ast(cur), "F");
                    string fk = pretty_print_colored(unwrap_f_gs(fc.get()), false);
                    if(seen_sa.insert(fk).second) v.seed_atoms.push_back(std::move(fc));
                }
            }
        }else if(pr.LHS == f_id && !in->children.empty()){
            u_pn fc = wrap_p_gs(copy_ast(cur), "F");
            string fk = pretty_print_colored(unwrap_f_gs(fc.get()), false);
            if(seen_sa.insert(fk).second) v.seed_atoms.push_back(std::move(fc));
        }
        (void)encloser_lhs;
        for(const auto& ch:in->children) self(self, ch.get(), pr.LHS);
    };

    walk(walk, goal_ast, invalid);
    for(const node* p:initial_proven) walk(walk, p, invalid);

    if(v.vars.empty()){
        for(size_t i=0; i<symbol_table.size(); ++i){
            if(symbol_table[i].type == stype::nv){ v.vars.push_back(i); break; }
        }
    }
    return v;
}

static bool gs_axiom_allowed(const GraphSearchConfig& cfg, const string& ax){
    return cfg.locked_axioms.count(ax) == 0;
}

static bool gs_rule_allowed(const GraphSearchConfig& cfg, const string& rule){
    if(cfg.locked_rules.count(rule)) return false;
    if((rule == "PC" || rule == "PC1") && (cfg.locked_rules.count("PC") || cfg.locked_rules.count("PC1")))
        return false;
    return true;
}

static bool check_any_unlocked_axiom_or_taut(const node* f, const GraphSearchConfig& cfg){
    static const vector<string> fol_axs = {"E1","E2","E3","Q1","Q2"};
    static const vector<string> zfc_axs = {
        "extension","regularity","specification","pairing","union","power","infinity","replacement","choice"
    };
    static const vector<string> pa_axs = {"PA1","PA2","PA_ind"};
    for(const string& ax:fol_axs){
        if(gs_axiom_allowed(cfg, ax) && check_axiom(ax, f)) return true;
    }
    if(current_theory == FormalTheory::ZFC){
        for(const string& ax:zfc_axs){
            if(gs_axiom_allowed(cfg, ax) && check_axiom(ax, f)) return true;
        }
    }else if(current_theory == FormalTheory::PA){
        for(const string& ax:pa_axs){
            if(gs_axiom_allowed(cfg, ax) && check_axiom(ax, f)) return true;
        }
    }
    if(gs_rule_allowed(cfg, "PC2") && rule_PC2({}, f)) return true;
    if(gs_rule_allowed(cfg, "PC") && rule_PC({}, f)) return true;
    return false;
}

} // namespace

GraphSearchResult run_graph_search(const node* goal_ast, const vector<const node*>& initial_proven,
                                   const unordered_set<size_t>& assumed_vars,
                                   const GraphSearchConfig& cfg){
    SearchBudget budget{std::chrono::steady_clock::now(), cfg.time_limit_sec, cfg.space_limit, 0};
    GraphSearchResult res;
    if(!goal_ast){
        res.reason = "Goal formula AST is null";
        return res;
    }

    auto canon_key = [](const node* n){
        return pretty_print_colored(unwrap_f_gs(n), false);
    };
    auto is_goal = [&](const node* n){
        return ast_equals(unwrap_f_gs(n), unwrap_f_gs(goal_ast), true);
    };

    vector<u_pn> proven_pool;
    unordered_set<string> proven_keys;
    vector<u_pn> term_pool;
    unordered_set<string> term_keys;
    vector<u_pn> formula_pool;
    unordered_set<string> formula_keys;
    vector<size_t> term_start_by_depth;
    vector<size_t> form_start_by_depth;

    auto total_structs = [&](){
        return term_pool.size() + formula_pool.size() + proven_pool.size();
    };

    auto add_proven = [&](u_pn f) -> bool{
        budget.tick(total_structs() + 1);
        string k = canon_key(f.get());
        if(proven_keys.count(k)){
            for(const auto& p:proven_pool){
                if(ast_equals(unwrap_f_gs(p.get()), unwrap_f_gs(f.get()), true)) return false;
            }
        }
        bool solved = is_goal(f.get());
        proven_keys.insert(k);
        proven_pool.push_back(std::move(f));
        return solved;
    };

    auto direct_goal_entailed = [&]() -> bool{
        budget.check_time();
        for(const auto& p:proven_pool){
            if(is_goal(p.get())) return true;
        }
        if(check_any_unlocked_axiom_or_taut(goal_ast, cfg)) return true;

        vector<const node*> raw_ptrs;
        raw_ptrs.reserve(proven_pool.size());
        for(const auto& p:proven_pool) raw_ptrs.push_back(p.get());

        // Single-premise rules (QR1, QR2, MP/PC2/PC)
        for(const node* p:raw_ptrs){
            budget.check_time();
            if(gs_rule_allowed(cfg, "QR1") && rule_QR1({p}, goal_ast, assumed_vars)) return true;
            if(gs_rule_allowed(cfg, "QR2") && rule_QR2({p}, goal_ast, assumed_vars)) return true;
            if(gs_rule_allowed(cfg, "PC2") && rule_PC2({p}, goal_ast)) return true;
            if(gs_rule_allowed(cfg, "PC") && rule_PC({p}, goal_ast)) return true;
        }

        // Conjunction target when both halves already proved
        const node *gl = nullptr, *gr = nullptr;
        if(decomp_bin_gs(goal_ast, sym_of_gs("∧"), gl, gr)){
            bool hl = false, hr = false;
            for(const auto& p:proven_pool){
                if(ast_equals(unwrap_f_gs(p.get()), unwrap_f_gs(gl), true)) hl = true;
                if(ast_equals(unwrap_f_gs(p.get()), unwrap_f_gs(gr), true)) hr = true;
            }
            if(hl && hr && (gs_rule_allowed(cfg, "PC2") || gs_rule_allowed(cfg, "PC"))) return true;
        }

        // Combined pool check (exact PC2 / bounded PC) over up to 16 most recent / initial premises
        if(!raw_ptrs.empty() && (gs_rule_allowed(cfg, "PC2") || gs_rule_allowed(cfg, "PC"))){
            vector<const node*> sub;
            size_t cap = min<size_t>(raw_ptrs.size(), 16);
            for(size_t i=0; i<cap; ++i) sub.push_back(raw_ptrs[i]);
            if(gs_rule_allowed(cfg, "PC2") && rule_PC2(sub, goal_ast)) return true;
            if(cap <= 6 && gs_rule_allowed(cfg, "PC") && rule_PC(sub, goal_ast)) return true;
            // Also check latest derived slice if pool grew past 16
            if(raw_ptrs.size() > 16){
                vector<const node*> tail(raw_ptrs.end() - 16, raw_ptrs.end());
                if(gs_rule_allowed(cfg, "PC2") && rule_PC2(tail, goal_ast)) return true;
            }
        }
        return false;
    };

    try{
        // Seed existing proven theorems
        for(const node* p:initial_proven){
            if(p) add_proven(copy_ast(p));
        }

        if(direct_goal_entailed()){
            res.proved = true;
            res.generated_structures = total_structs();
            res.derived_theorems = proven_pool.size();
            res.elapsed_sec = budget.elapsed();
            res.reason = "Proved directly from axioms/premises";
            return res;
        }

        SearchVocab vocab = extract_vocab_gs(goal_ast, initial_proven);
        size_t t_id = pre_defined_map.at("T"), u_id = pre_defined_map.at("U");
        size_t v_id = pre_defined_map.at("V"), f_id = pre_defined_map.at("F");
        size_t eq_id = sym_of_gs("="), mem_id = sym_of_gs("∈");
        size_t neg_id = sym_of_gs("¬"), con_id = sym_of_gs("∧"), dis_id = sym_of_gs("∨");
        size_t imp_id = sym_of_gs("⇒"), iff_id = sym_of_gs("⇔");
        size_t fa_id = sym_of_gs("∀"), ex_id = sym_of_gs("∃");
        size_t top_id = sym_of_gs("⊤"), bot_id = sym_of_gs("⊥");

        auto finish_success = [&](size_t depth, const string& why){
            res.proved = true;
            res.depth_reached = depth;
            res.generated_structures = total_structs();
            res.derived_theorems = proven_pool.size();
            res.elapsed_sec = budget.elapsed();
            res.reason = why;
            return res;
        };

        auto register_term = [&](u_pn tm){
            budget.tick(total_structs() + 1);
            string k = pretty_print_colored(tm.get(), false);
            if(term_keys.insert(k).second) term_pool.push_back(std::move(tm));
        };

        // Checks each newly generated formula against axioms/tautologies immediately upon creation.
        auto register_formula = [&](u_pn fm, size_t cur_depth) -> bool{
            budget.tick(total_structs() + 1);
            string k = canon_key(fm.get());
            if(!formula_keys.insert(k).second) return false;
            formula_pool.push_back(std::move(fm));
            const node* fptr = formula_pool.back().get();
            if(check_any_unlocked_axiom_or_taut(fptr, cfg)){
                if(add_proven(copy_ast(fptr))) return true;
                if(is_goal(fptr)) return true;
            }
            (void)cur_depth;
            return false;
        };

        // Instantiate rule template recursively across term_pool indices
        auto instantiate_rule_args = [&](const RuleTemplate& rt, bool for_formula, size_t cur_depth,
                                         size_t t0_lo, size_t t_end) -> bool{
            size_t k = rt.slot_nts.size();
            vector<const node*> chosen(k, nullptr);
            vector<size_t> chosen_v(k, 0);
            size_t invalid = static_cast<size_t>(-1);

            auto build_and_emit = [&](bool touched_new) -> bool{
                if(!touched_new && cur_depth > 0) return false;
                vu_pn ch;
                ch.reserve(k);
                const production_rule& pr = rule_table[rt.rule_id]->first;
                for(size_t i=0; i<k; ++i){
                    size_t s = rt.slot_nts[i];
                    if(s == invalid){
                        ch.push_back(mk_leaf_gs(pr.RHS[i], 0));
                    }else if(s == v_id){
                        vu_pn vch; vch.push_back(mk_leaf_gs(chosen_v[i], 0));
                        ch.push_back(mk_int_gs(find_rule_gs(v_id, {chosen_v[i]}), std::move(vch)));
                    }else if(s == u_id){
                        // Extract inner U child if term_pool item is T -> U
                        const node* tp = chosen[i];
                        const auto* tin = dynamic_cast<const Internal*>(tp);
                        if(!tin || tin->children.size() != 1 || rule_table[tin->rule_id]->first.RHS[0] != u_id) return false;
                        ch.push_back(copy_ast(tin->children[0].get()));
                    }else{
                        ch.push_back(copy_ast(chosen[i]));
                    }
                }
                u_pn built = mk_int_gs(rt.rule_id, std::move(ch));
                if(pr.LHS == u_id){
                    vu_pn tch; tch.push_back(std::move(built));
                    built = mk_int_gs(find_rule_gs(t_id, {u_id}), std::move(tch));
                }else if(pr.LHS == f_id){
                    built = wrap_p_gs(std::move(built), "F");
                }
                if(for_formula) return register_formula(std::move(built), cur_depth);
                register_term(std::move(built));
                return false;
            };

            auto dfs = [&](auto& self, size_t idx, bool touched_new) -> bool{
                budget.check_time();
                if(idx == k) return build_and_emit(touched_new);
                size_t s = rt.slot_nts[idx];
                if(s == invalid) return self(self, idx + 1, touched_new);
                if(s == v_id){
                    for(size_t vid:vocab.vars){
                        chosen_v[idx] = vid;
                        if(self(self, idx + 1, touched_new)) return true;
                    }
                    return false;
                }
                for(size_t ti=0; ti<t_end; ++ti){
                    chosen[idx] = term_pool[ti].get();
                    bool nt = touched_new || (ti >= t0_lo);
                    if(self(self, idx + 1, nt)) return true;
                }
                return false;
            };
            return dfs(dfs, 0, cur_depth == 0);
        };

        auto run_closure_slice = [&](size_t depth) -> bool{
            bool allow_pc = gs_rule_allowed(cfg, "PC") || gs_rule_allowed(cfg, "PC2");
            for(int pass=0; pass<4; ++pass){
                bool changed = false;
                size_t p_sz = proven_pool.size();

                for(size_t i=0; i<p_sz; ++i){
                    budget.check_time();
                    const node* pi = proven_pool[i].get();

                    // Conjunction elimination & double negation elimination
                    if(allow_pc){
                        const node *l = nullptr, *r = nullptr;
                        if(decomp_bin_gs(pi, con_id, l, r)){
                            u_pn fl = wrap_p_gs(copy_ast(unwrap_f_gs(l)), "F");
                            u_pn fr = wrap_p_gs(copy_ast(unwrap_f_gs(r)), "F");
                            if(add_proven(std::move(fl))){ changed = true; if(is_goal(proven_pool.back().get())) return true; }
                            if(add_proven(std::move(fr))){ changed = true; if(is_goal(proven_pool.back().get())) return true; }
                        }
                        if(decomp_bin_gs(pi, iff_id, l, r)){
                            if(add_proven(mk_bin_f_gs(l, imp_id, r))){ changed = true; if(is_goal(proven_pool.back().get())) return true; }
                            if(add_proven(mk_bin_f_gs(r, imp_id, l))){ changed = true; if(is_goal(proven_pool.back().get())) return true; }
                        }
                        const node *nn = nullptr, *nn2 = nullptr;
                        if(decomp_un_gs(pi, neg_id, nn) && decomp_un_gs(nn, neg_id, nn2)){
                            if(add_proven(wrap_p_gs(copy_ast(unwrap_f_gs(nn2)), "F"))){
                                changed = true;
                                if(is_goal(proven_pool.back().get())) return true;
                            }
                        }
                    }

                    // Universal instantiation (Q1 + MP) when Q1 and MP/PC allowed
                    size_t qv = 0; const node* qbody = nullptr;
                    if(allow_pc && gs_axiom_allowed(cfg, "Q1") && decomp_quant_gs(pi, fa_id, qv, qbody)){
                        size_t tcap = min<size_t>(term_pool.size(), 12);
                        for(size_t ti=0; ti<tcap; ++ti){
                            budget.check_time();
                            subst_result sr = substitute_term_for_var(qbody, qv, term_pool[ti].get(), 0);
                            if(!sr.satisfiability_changed){
                                u_pn inst = wrap_p_gs(copy_ast(unwrap_f_gs(sr.ast.get())), "F");
                                if(add_proven(std::move(inst))){
                                    changed = true;
                                    if(is_goal(proven_pool.back().get())) return true;
                                }
                            }
                        }
                    }

                    // Modus Ponens & Hypothetical Syllogism & Biconditional detachment
                    auto in_proven_or_conj = [&](auto& self, const node* expr) -> bool{
                        string ek = canon_key(expr);
                        if(proven_keys.count(ek)){
                            for(const auto& p:proven_pool){
                                if(ast_equals(unwrap_f_gs(p.get()), unwrap_f_gs(expr), true)) return true;
                            }
                        }
                        const node *cl = nullptr, *cr = nullptr;
                        if(decomp_bin_gs(expr, con_id, cl, cr)) return self(self, cl) && self(self, cr);
                        return false;
                    };
                    const node *al = nullptr, *ar = nullptr;
                    if(allow_pc && decomp_bin_gs(pi, imp_id, al, ar)){
                        if(in_proven_or_conj(in_proven_or_conj, al)){
                            if(add_proven(wrap_p_gs(copy_ast(unwrap_f_gs(ar)), "F"))){
                                changed = true;
                                if(is_goal(proven_pool.back().get())) return true;
                            }
                        }
                        for(size_t j=0; j<p_sz; ++j){
                            budget.check_time();
                            const node* pj = proven_pool[j].get();
                            const node *bl = nullptr, *br = nullptr;
                            if(decomp_bin_gs(pj, imp_id, bl, br) && ast_equals(unwrap_f_gs(ar), unwrap_f_gs(bl), true)){
                                if(add_proven(mk_bin_f_gs(al, imp_id, br))){
                                    changed = true;
                                    if(is_goal(proven_pool.back().get())) return true;
                                }
                            }
                        }
                    }

                    // Quantifier rules QR1 / QR2 over active vocabulary vars
                    if(decomp_bin_gs(pi, imp_id, al, ar)){
                        for(size_t v_from:vocab.vars){
                            if(v_from >= symbol_table.size() || symbol_table[v_from].type != stype::nv || assumed_vars.count(v_from))
                                continue;
                            for(size_t v_to:vocab.vars){
                                budget.check_time();
                                if(gs_rule_allowed(cfg, "QR1") && !is_free_in_gs(v_from, al)){
                                    subst_result sr = change_free_var(ar, v_from, v_to, 0);
                                    if(!sr.satisfiability_changed){
                                        u_pn cand = mk_bin_f_gs(al, imp_id, mk_quant_f_gs(fa_id, v_to, sr.ast.get()).get());
                                        if(rule_QR1({pi}, cand.get(), assumed_vars)){
                                            if(add_proven(std::move(cand))){
                                                changed = true;
                                                if(is_goal(proven_pool.back().get())) return true;
                                            }
                                        }
                                    }
                                }
                                if(gs_rule_allowed(cfg, "QR2") && !is_free_in_gs(v_from, ar)){
                                    subst_result sr = change_free_var(al, v_from, v_to, 0);
                                    if(!sr.satisfiability_changed){
                                        u_pn cand = mk_bin_f_gs(mk_quant_f_gs(ex_id, v_to, sr.ast.get()).get(), imp_id, ar);
                                        if(rule_QR2({pi}, cand.get(), assumed_vars)){
                                            if(add_proven(std::move(cand))){
                                                changed = true;
                                                if(is_goal(proven_pool.back().get())) return true;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if(direct_goal_entailed()) return true;
                if(!changed) break;
            }
            (void)depth;
            return false;
        };

        // Main dovetailing breadth-first loop across structural depths d = 0, 1, 2, ...
        for(size_t depth = 0; ; ++depth){
            res.depth_reached = depth;
            budget.check_time();

            size_t t_prev_end = term_pool.size();
            size_t f_prev_end = formula_pool.size();
            term_start_by_depth.push_back(t_prev_end);
            form_start_by_depth.push_back(f_prev_end);

            // Stage A: Generate depth-d terms
            if(depth == 0){
                for(size_t vid:vocab.vars) register_term(mk_t_var_gs(vid));
                for(size_t rid:vocab.zero_term_rules){
                    const production_rule& pr = rule_table[rid]->first;
                    vu_pn uch; uch.push_back(mk_leaf_gs(pr.RHS[0], 0));
                    u_pn un = mk_int_gs(rid, std::move(uch));
                    vu_pn tch; tch.push_back(std::move(un));
                    register_term(mk_int_gs(find_rule_gs(t_id, {u_id}), std::move(tch)));
                }
                for(auto& st:vocab.seed_terms) register_term(copy_ast(st.get()));
            }else{
                size_t prev_lo = term_start_by_depth[depth - 1];
                for(const auto& rt:vocab.term_ops)
                    instantiate_rule_args(rt, false, depth, prev_lo, t_prev_end);
            }

            // Stage B: Generate depth-d formulas & test axioms immediately
            size_t t_now_end = term_pool.size();
            if(depth == 0){
                if(vocab.use_bot){
                    vu_pn bc; bc.push_back(mk_leaf_gs(bot_id, 0));
                    if(register_formula(wrap_p_gs(mk_int_gs(find_rule_gs(f_id, {bot_id}), std::move(bc)), "F"), 0))
                        return finish_success(depth, "Proved during depth-0 formula search");
                    vu_pn tc; tc.push_back(mk_leaf_gs(top_id, 0));
                    if(register_formula(wrap_p_gs(mk_int_gs(find_rule_gs(f_id, {top_id}), std::move(tc)), "F"), 0))
                        return finish_success(depth, "Proved during depth-0 formula search");
                }
                for(size_t rid:vocab.zero_form_rules){
                    const production_rule& pr = rule_table[rid]->first;
                    vu_pn zc; zc.push_back(mk_leaf_gs(pr.RHS[0], 0));
                    if(register_formula(wrap_p_gs(mk_int_gs(rid, std::move(zc)), "F"), 0))
                        return finish_success(depth, "Proved during depth-0 formula search");
                }
                for(auto& sa:vocab.seed_atoms){
                    if(register_formula(copy_ast(sa.get()), 0))
                        return finish_success(depth, "Proved on seed formula at depth 0");
                }
                for(size_t i=0; i<t_now_end; ++i){
                    for(size_t j=0; j<t_now_end; ++j){
                        if(eq_id != static_cast<size_t>(-1)){
                            if(register_formula(mk_rel_t_gs(eq_id, term_pool[i].get(), term_pool[j].get()), 0))
                                return finish_success(depth, "Proved during depth-0 equality scan");
                        }
                        if(vocab.use_mem && mem_id != static_cast<size_t>(-1)){
                            if(register_formula(mk_rel_t_gs(mem_id, term_pool[i].get(), term_pool[j].get()), 0))
                                return finish_success(depth, "Proved during depth-0 membership scan");
                        }
                    }
                }
                for(const auto& rt:vocab.rel_ops){
                    if(instantiate_rule_args(rt, true, 0, 0, t_now_end))
                        return finish_success(depth, "Proved during depth-0 relation scan");
                }
            }else{
                // Newly enabled atomic formulas using depth-d terms
                if(t_now_end > t_prev_end){
                    for(size_t i=0; i<t_now_end; ++i){
                        for(size_t j=0; j<t_now_end; ++j){
                            if(i < t_prev_end && j < t_prev_end) continue;
                            if(eq_id != static_cast<size_t>(-1)){
                                if(register_formula(mk_rel_t_gs(eq_id, term_pool[i].get(), term_pool[j].get()), depth))
                                    return finish_success(depth, "Proved during equality expansion");
                            }
                            if(vocab.use_mem && mem_id != static_cast<size_t>(-1)){
                                if(register_formula(mk_rel_t_gs(mem_id, term_pool[i].get(), term_pool[j].get()), depth))
                                    return finish_success(depth, "Proved during membership expansion");
                            }
                        }
                    }
                    for(const auto& rt:vocab.rel_ops){
                        if(instantiate_rule_args(rt, true, depth, t_prev_end, t_now_end))
                            return finish_success(depth, "Proved during relation expansion");
                    }
                }

                // Compound formulas (negation, quantifiers, binary connectives) over prior layer
                size_t f_lo = form_start_by_depth[depth - 1];
                for(size_t i=f_lo; i<f_prev_end; ++i){
                    if(register_formula(mk_neg_f_gs(formula_pool[i].get()), depth))
                        return finish_success(depth, "Proved via negation expansion");
                    for(size_t vid:vocab.vars){
                        if(register_formula(mk_quant_f_gs(fa_id, vid, formula_pool[i].get()), depth))
                            return finish_success(depth, "Proved via universal expansion");
                        if(register_formula(mk_quant_f_gs(ex_id, vid, formula_pool[i].get()), depth))
                            return finish_success(depth, "Proved via existential expansion");
                    }
                }
                const vs_t bin_ops = {imp_id, con_id, dis_id, iff_id};
                for(size_t op:bin_ops){
                    if(op == static_cast<size_t>(-1)) continue;
                    for(size_t i=0; i<f_prev_end; ++i){
                        for(size_t j=0; j<f_prev_end; ++j){
                            if(i < f_lo && j < f_lo) continue;
                            if(register_formula(mk_bin_f_gs(formula_pool[i].get(), op, formula_pool[j].get()), depth))
                                return finish_success(depth, "Proved via connective expansion");
                        }
                    }
                }
            }

            // Stage C: Interleave deductive closure (dovetailing step!)
            if(run_closure_slice(depth))
                return finish_success(depth, "Proved during forward deductive closure at depth " + std::to_string(depth));
        }
    }catch(const SearchStopped& st){
        res.proved = false;
        res.generated_structures = total_structs();
        res.derived_theorems = proven_pool.size();
        res.elapsed_sec = budget.elapsed();
        res.reason = st.msg;
        return res;
    }
}
