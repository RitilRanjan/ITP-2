#include "NormalForms.h"
#include <cfloat>

static constexpr size_t INVALID_SYM = static_cast<size_t>(-1);

static size_t sym_of(const string& name){
    auto it = symbol_map.find(name);
    return it == symbol_map.end() ? INVALID_SYM : it->second;
}

static size_t find_rule_id(size_t lhs, const vs_t& rhs){
    auto it = rule_map.lower_bound(production_rule(lhs, rhs, -FLT_MAX));
    if(it != rule_map.end() && it->first.LHS == lhs && it->first.RHS == rhs) return it->second;
    throw runtime_error("Missing required rule in NormalForms");
}

static u_pn mk_leaf(size_t sym_id, size_t space = 0){
    auto lf = std::make_unique<leaf>();
    lf->symbol_id = sym_id;
    lf->space = space;
    return lf;
}

static u_pn mk_internal(size_t rule_id, vu_pn ch){
    auto in = std::make_unique<Internal>();
    in->rule_id = rule_id;
    in->children = std::move(ch);
    return in;
}

static const node* unwrap_p(const node* n){
    size_t p_id = pre_defined_map.at("P");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == p_id) n = in->children[0].get();
        else break;
    }
    return n;
}

static const node* unwrap_f(const node* n){
    size_t lp = sym_of("("), rp = sym_of(")");
    while(true){
        n = unwrap_p(n);
        const auto* in = dynamic_cast<const Internal*>(n);
        if(in && in->children.size() == 3){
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

static u_pn wrap_p(u_pn f){
    size_t p_id = pre_defined_map.at("P"), f_id = pre_defined_map.at("F");
    vu_pn ch;
    ch.push_back(std::move(f));
    return mk_internal(find_rule_id(p_id, {f_id}), std::move(ch));
}

static u_pn wrap_f_paren(u_pn f){
    size_t f_id = pre_defined_map.at("F"), lp = sym_of("("), rp = sym_of(")");
    vu_pn ch;
    ch.push_back(mk_leaf(lp, 0));
    ch.push_back(std::move(f));
    ch.push_back(mk_leaf(rp, 0));
    return mk_internal(find_rule_id(f_id, {lp, f_id, rp}), std::move(ch));
}

static bool is_compound_bin_or_quant(const node* n){
    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in || in->children.size() != 3) return false;
    size_t lp = sym_of("("), rp = sym_of(")");
    const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
    const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
    if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp) return false;
    const auto* op0 = l0;
    if(op0 && (op0->symbol_id == sym_of("∀") || op0->symbol_id == sym_of("∃"))) return true;
    const auto* op1 = dynamic_cast<const leaf*>(in->children[1].get());
    return op1 && (op1->symbol_id == sym_of("∧") || op1->symbol_id == sym_of("∨") ||
                   op1->symbol_id == sym_of("⇒") || op1->symbol_id == sym_of("⇔"));
}

static u_pn paren_if_compound(u_pn f){
    if(is_compound_bin_or_quant(f.get())) return wrap_f_paren(std::move(f));
    return f;
}

static u_pn mk_f_const(size_t cid){
    size_t f_id = pre_defined_map.at("F");
    vu_pn ch;
    ch.push_back(mk_leaf(cid, 0));
    return mk_internal(find_rule_id(f_id, {cid}), std::move(ch));
}

static u_pn mk_f_not(u_pn child){
    size_t f_id = pre_defined_map.at("F"), neg = sym_of("¬");
    child = paren_if_compound(std::move(child));
    vu_pn ch;
    ch.push_back(mk_leaf(neg, 0));
    ch.push_back(std::move(child));
    return mk_internal(find_rule_id(f_id, {neg, f_id}), std::move(ch));
}

static u_pn mk_f_bin(size_t op_id, u_pn l, u_pn r){
    size_t f_id = pre_defined_map.at("F");
    l = paren_if_compound(std::move(l));
    r = paren_if_compound(std::move(r));
    auto set_sp = [](node* nd, size_t sp){
        while(auto* in = dynamic_cast<Internal*>(nd)){
            if(in->children.empty()) return;
            nd = in->children[0].get();
        }
        if(auto* lf = dynamic_cast<leaf*>(nd)) lf->space = sp;
    };
    set_sp(l.get(), 0);
    set_sp(r.get(), 1);
    vu_pn ch;
    ch.push_back(std::move(l));
    ch.push_back(mk_leaf(op_id, 1));
    ch.push_back(std::move(r));
    return mk_internal(find_rule_id(f_id, {f_id, op_id, f_id}), std::move(ch));
}

static u_pn mk_f_quant(size_t q_id, size_t var_id, u_pn body){
    size_t f_id = pre_defined_map.at("F"), v_id = pre_defined_map.at("V");
    body = wrap_f_paren(std::move(body));
    auto set_sp = [](node* nd, size_t sp){
        while(auto* in = dynamic_cast<Internal*>(nd)){
            if(in->children.empty()) return;
            nd = in->children[0].get();
        }
        if(auto* lf = dynamic_cast<leaf*>(nd)) lf->space = sp;
    };
    set_sp(body.get(), 1);
    vu_pn vch;
    vch.push_back(mk_leaf(var_id, 0));
    u_pn v_node = mk_internal(find_rule_id(v_id, {var_id}), std::move(vch));
    vu_pn ch;
    ch.push_back(mk_leaf(q_id, 0));
    ch.push_back(std::move(v_node));
    ch.push_back(std::move(body));
    return mk_internal(find_rule_id(f_id, {q_id, v_id, f_id}), std::move(ch));
}

static size_t extract_var(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() != 1) return INVALID_SYM;
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    return lf ? lf->symbol_id : INVALID_SYM;
}

static u_pn elim_imp_iff(const node* n){
    n = unwrap_f(n);
    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in) return copy_ast(n);

    size_t neg = sym_of("¬"), tand = sym_of("∧"), tor = sym_of("∨");
    size_t timp = sym_of("⇒"), tiff = sym_of("⇔"), tall = sym_of("∀"), tex = sym_of("∃");

    if(in->children.size() == 2){
        const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
        if(op && op->symbol_id == neg) return mk_f_not(elim_imp_iff(in->children[1].get()));
    }
    if(in->children.size() == 3){
        const auto* op0 = dynamic_cast<const leaf*>(in->children[0].get());
        if(op0 && (op0->symbol_id == tall || op0->symbol_id == tex)){
            size_t bv = extract_var(in->children[1].get());
            return mk_f_quant(op0->symbol_id, bv, elim_imp_iff(in->children[2].get()));
        }
        const auto* op1 = dynamic_cast<const leaf*>(in->children[1].get());
        if(op1){
            if(op1->symbol_id == tand || op1->symbol_id == tor){
                return mk_f_bin(op1->symbol_id, elim_imp_iff(in->children[0].get()),
                                elim_imp_iff(in->children[2].get()));
            }
            if(op1->symbol_id == timp){
                return mk_f_bin(tor, mk_f_not(elim_imp_iff(in->children[0].get())),
                                elim_imp_iff(in->children[2].get()));
            }
            if(op1->symbol_id == tiff){
                u_pn l1 = elim_imp_iff(in->children[0].get());
                u_pn r1 = elim_imp_iff(in->children[2].get());
                u_pn l2 = copy_ast(l1.get());
                u_pn r2 = copy_ast(r1.get());
                return mk_f_bin(tor, mk_f_bin(tand, std::move(l1), std::move(r1)),
                                mk_f_bin(tand, mk_f_not(std::move(l2)), mk_f_not(std::move(r2))));
            }
        }
    }
    return copy_ast(n);
}

static u_pn push_neg_in(const node* n, bool negate){
    n = unwrap_f(n);
    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in) return negate ? mk_f_not(copy_ast(n)) : copy_ast(n);

    size_t neg = sym_of("¬"), tand = sym_of("∧"), tor = sym_of("∨");
    size_t tall = sym_of("∀"), tex = sym_of("∃"), ttop = sym_of("⊤"), tbot = sym_of("⊥");

    if(in->children.size() == 1){
        const auto* lf = dynamic_cast<const leaf*>(in->children[0].get());
        if(lf && lf->symbol_id == ttop) return mk_f_const(negate ? tbot : ttop);
        if(lf && lf->symbol_id == tbot) return mk_f_const(negate ? ttop : tbot);
    }
    if(in->children.size() == 2){
        const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
        if(op && op->symbol_id == neg) return push_neg_in(in->children[1].get(), !negate);
    }
    if(in->children.size() == 3){
        const auto* op0 = dynamic_cast<const leaf*>(in->children[0].get());
        if(op0 && (op0->symbol_id == tall || op0->symbol_id == tex)){
            size_t bv = extract_var(in->children[1].get());
            size_t q_out = negate ? (op0->symbol_id == tall ? tex : tall) : op0->symbol_id;
            return mk_f_quant(q_out, bv, push_neg_in(in->children[2].get(), negate));
        }
        const auto* op1 = dynamic_cast<const leaf*>(in->children[1].get());
        if(op1 && (op1->symbol_id == tand || op1->symbol_id == tor)){
            size_t op_out = negate ? (op1->symbol_id == tand ? tor : tand) : op1->symbol_id;
            return mk_f_bin(op_out, push_neg_in(in->children[0].get(), negate),
                            push_neg_in(in->children[2].get(), negate));
        }
    }
    return negate ? mk_f_not(copy_ast(n)) : copy_ast(n);
}

static size_t allocate_fresh_nv(const unordered_set<size_t>& avoid){
    for(size_t k=0; ; ++k){
        string name = "_q" + std::to_string(k);
        if(symbol_map.count(name) || pre_defined_map.count(name)) continue;
        size_t id = symbol_table.size();
        symbol_map[name] = id;
        symbol_table.emplace_back(name, stype::nv);
        add_rule(pre_defined_map.at("V"), {id}, 0.0f);
        if(!avoid.count(id)) return id;
    }
}

struct PrenexParts{
    vector<pair<size_t, size_t>> quants;// (∀|∃, var_id)
    u_pn matrix;
};

static unordered_set<size_t> vars_in_ast(const node* n){
    var_summary vs = analyze_variables(n);
    unordered_set<size_t> out = std::move(vs.explicit_free);
    for(size_t v:vs.implicit_free) out.insert(v);
    for(size_t v:vs.explicit_bound) out.insert(v);
    for(size_t v:vs.implicit_bound) out.insert(v);
    return out;
}

static PrenexParts pull_quantifiers(const node* n){
    n = unwrap_f(n);
    const auto* in = dynamic_cast<const Internal*>(n);
    size_t tall = sym_of("∀"), tex = sym_of("∃"), tand = sym_of("∧"), tor = sym_of("∨");

    if(in && in->children.size() == 3){
        const auto* op0 = dynamic_cast<const leaf*>(in->children[0].get());
        if(op0 && (op0->symbol_id == tall || op0->symbol_id == tex)){
            size_t bv = extract_var(in->children[1].get());
            PrenexParts sub = pull_quantifiers(in->children[2].get());
            sub.quants.insert(sub.quants.begin(), {op0->symbol_id, bv});
            return sub;
        }
        const auto* op1 = dynamic_cast<const leaf*>(in->children[1].get());
        if(op1 && (op1->symbol_id == tand || op1->symbol_id == tor)){
            PrenexParts lp = pull_quantifiers(in->children[0].get());
            PrenexParts rp = pull_quantifiers(in->children[2].get());
            unordered_set<size_t> l_vars = vars_in_ast(lp.matrix.get());
            unordered_set<size_t> r_vars = vars_in_ast(rp.matrix.get());
            for(auto& q:lp.quants) l_vars.insert(q.second);
            for(auto& q:rp.quants) r_vars.insert(q.second);

            unordered_set<size_t> avoid = l_vars;
            for(size_t v:r_vars) avoid.insert(v);

            vector<pair<size_t, size_t>> merged;
            for(auto& [q, v]:lp.quants){
                if(r_vars.count(v)){
                    size_t fv = allocate_fresh_nv(avoid);
                    avoid.insert(fv);
                    var_summary mvs = analyze_variables(lp.matrix.get());
                    if(!mvs.implicit_free.count(v)){
                        lp.matrix = change_free_var(lp.matrix.get(), v, fv, 0).ast;
                    }
                    merged.emplace_back(q, fv);
                }else merged.emplace_back(q, v);
            }
            for(auto& [q, v]:rp.quants){
                if(l_vars.count(v) || avoid.count(v)){
                    // Check if any merged var or free var in L uses v
                    bool conflict = l_vars.count(v) > 0;
                    for(const auto& mq:merged) if(mq.second == v) conflict = true;
                    if(conflict){
                        size_t fv = allocate_fresh_nv(avoid);
                        avoid.insert(fv);
                        var_summary mvs = analyze_variables(rp.matrix.get());
                        if(!mvs.implicit_free.count(v)){
                            rp.matrix = change_free_var(rp.matrix.get(), v, fv, 0).ast;
                        }
                        merged.emplace_back(q, fv);
                        continue;
                    }
                }
                merged.emplace_back(q, v);
            }
            return PrenexParts{std::move(merged), mk_f_bin(op1->symbol_id, std::move(lp.matrix), std::move(rp.matrix))};
        }
    }
    return PrenexParts{{}, copy_ast(n)};
}

static u_pn wrap_quants(const vector<pair<size_t, size_t>>& quants, u_pn mat){
    for(auto it = quants.rbegin(); it != quants.rend(); ++it)
        mat = mk_f_quant(it->first, it->second, std::move(mat));
    return wrap_p(std::move(mat));
}

u_pn to_prenex_cnf(const node* fol_root){
    if(!fol_root) throw runtime_error("Null AST passed to to_prenex_cnf");
    u_pn no_imp = elim_imp_iff(fol_root);
    u_pn nnf = push_neg_in(no_imp.get(), false);
    PrenexParts pp = pull_quantifiers(nnf.get());
    u_pn p_mat = wrap_p(std::move(pp.matrix));
    u_pn mat_cnf = fol_to_cnf_sequent(p_mat.get());
    return wrap_quants(pp.quants, copy_ast(unwrap_p(mat_cnf.get())));
}

u_pn to_prenex_dnf(const node* fol_root){
    if(!fol_root) throw runtime_error("Null AST passed to to_prenex_dnf");
    u_pn no_imp = elim_imp_iff(fol_root);
    u_pn nnf = push_neg_in(no_imp.get(), false);
    PrenexParts pp = pull_quantifiers(nnf.get());
    u_pn neg_mat = wrap_p(push_neg_in(pp.matrix.get(), true));
    u_pn neg_cnf = fol_to_cnf_sequent(neg_mat.get());
    u_pn mat_dnf = push_neg_in(neg_cnf.get(), true);
    return wrap_quants(pp.quants, std::move(mat_dnf));
}

static bool is_free_in(size_t var_id, const node* n){
    var_summary vs = analyze_variables(n);
    return vs.explicit_free.count(var_id) || vs.implicit_free.count(var_id);
}

static bool match_quant_prefix(const node* n, size_t q_id, size_t& var_out, const node*& body_out){
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 3) return false;
    const auto* q = dynamic_cast<const leaf*>(in->children[0].get());
    if(!q || q->symbol_id != q_id) return false;
    var_out = extract_var(in->children[1].get());
    body_out = in->children[2].get();
    return true;
}

static bool match_neg_exists(const node* n, size_t tex, size_t& var_out, const node*& body_out){
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 2) return false;
    const auto* neg = dynamic_cast<const leaf*>(in->children[0].get());
    if(!neg || neg->symbol_id != sym_of("¬")) return false;
    return match_quant_prefix(in->children[1].get(), tex, var_out, body_out);
}

static bool auto_prove_rec(const node* fol_root, size_t depth){
    if(!fol_root || depth > 48) return false;
    if(matches_any_axiom(fol_root)) return true;

    const node* u = unwrap_f(fol_root);
    const auto* in = dynamic_cast<const Internal*>(u);
    size_t timp = sym_of("⇒"), tor = sym_of("∨"), tall = sym_of("∀"), tex = sym_of("∃");

    // Check Φ ⇒ ∀x Ψ (x ∉ free(Φ)) or ∃x Φ ⇒ Ψ (x ∉ free(Ψ)), and CNF-equivalent disjunctions (A ∨ ∀x Ψ, ¬∃x Φ ∨ B)
    if(in && in->children.size() == 3){
        const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
        if(op && op->symbol_id == timp){
            const node* lhs = unwrap_f(in->children[0].get());
            const node* rhs = unwrap_f(in->children[2].get());
            size_t xv = 0;
            const node* body = nullptr;
            if(match_quant_prefix(rhs, tall, xv, body) && !is_free_in(xv, lhs)){
                u_pn stripped = wrap_p(mk_f_bin(timp, copy_ast(lhs), copy_ast(body)));
                if(auto_prove_rec(stripped.get(), depth + 1)) return true;
            }
            if(match_quant_prefix(lhs, tex, xv, body) && !is_free_in(xv, rhs)){
                u_pn stripped = wrap_p(mk_f_bin(timp, copy_ast(body), copy_ast(rhs)));
                if(auto_prove_rec(stripped.get(), depth + 1)) return true;
            }
        }
        if(op && op->symbol_id == tor){
            const node* lhs = unwrap_f(in->children[0].get());
            const node* rhs = unwrap_f(in->children[2].get());
            auto try_disj = [&](const node* qside, const node* other, bool q_is_left){
                size_t xv = 0;
                const node* body = nullptr;
                u_pn rep_side;
                if(match_quant_prefix(qside, tall, xv, body) && !is_free_in(xv, other)) rep_side = copy_ast(body);
                else if(match_neg_exists(qside, tex, xv, body) && !is_free_in(xv, other)) rep_side = mk_f_not(copy_ast(body));
                else return false;
                u_pn combined = q_is_left ? mk_f_bin(tor, std::move(rep_side), copy_ast(other))
                                          : mk_f_bin(tor, copy_ast(other), std::move(rep_side));
                u_pn wrapped = wrap_p(std::move(combined));
                return auto_prove_rec(wrapped.get(), depth + 1);
            };
            if(try_disj(lhs, rhs, true) || try_disj(rhs, lhs, false)) return true;
        }
    }

    // Propositional CNF clause decomposition via PC2 (Gentzen sequent calculus)
    vu_pn clauses = fol_to_cnf_clauses(fol_root);
    if(clauses.size() == 1 && ast_equals(clauses[0].get(), fol_root, true)) return false;
    if(clauses.size() == 1 && extract_var(unwrap_f(clauses[0].get())) == sym_of("⊤")) return true;
    for(const auto& c:clauses){
        if(!auto_prove_rec(c.get(), depth + 1)) return false;
    }
    return true;
}

bool auto_prove(const node* fol_root){
    return auto_prove_rec(fol_root, 0);
}
