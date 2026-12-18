#include "PropAbstraction.h"
#include <cfloat>
#include <unordered_map>

using std::make_shared;
using std::shared_ptr;

static size_t sym_id_of(const string& name){
    auto it = symbol_map.find(name);
    return it == symbol_map.end() ? static_cast<size_t>(-1) : it->second;
}

static size_t find_rule(size_t lhs, const vs_t& rhs){
    production_rule probe(lhs, rhs, -FLT_MAX);
    auto it = rule_map.lower_bound(probe);
    if(it != rule_map.end() && it->first.LHS == lhs && it->first.RHS == rhs) return it->second;
    throw runtime_error("Missing required grammar rule for LHS=" + symbol_table[lhs].name);
}

static const node* unwrap_p_unit(const node* n){
    auto pit = pre_defined_map.find("P");
    if(pit == pre_defined_map.end()) return n;
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(rule_table[in->rule_id]->first.LHS == pit->second && in->children.size() == 1)
            n = in->children[0].get();
        else break;
    }
    return n;
}

static size_t get_leading_sp(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.empty()) return 0;
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    return lf ? lf->space : 0;
}

static void set_leading_sp(node* n, size_t sp){
    while(auto* in = dynamic_cast<Internal*>(n)){
        if(in->children.empty()) return;
        n = in->children[0].get();
    }
    if(auto* lf = dynamic_cast<leaf*>(n)) lf->space = sp;
}

static u_pn make_leaf(size_t sym_id, size_t space = 0){
    auto lf = std::make_unique<leaf>();
    lf->symbol_id = sym_id;
    lf->space = space;
    return lf;
}

static u_pn make_internal(size_t rule_id, vu_pn children){
    auto in = std::make_unique<Internal>();
    in->rule_id = rule_id;
    in->children = std::move(children);
    return in;
}

static u_pn wrap_p(u_pn inner, const string& child_nt){
    size_t p_id = pre_defined_map.at("P");
    size_t c_id = pre_defined_map.at(child_nt);
    vu_pn ch;
    ch.push_back(std::move(inner));
    return make_internal(find_rule(p_id, {c_id}), std::move(ch));
}

prop_abstraction::prop_abstraction(prop_abstraction&& other) noexcept
    : prop_ast(std::move(other.prop_ast)),
      pv_to_fol(std::move(other.pv_to_fol)),
      created_pv_ids(std::move(other.created_pv_ids)),
      saved_symbol_size(other.saved_symbol_size),
      saved_rule_size(other.saved_rule_size),
      owns_temps(other.owns_temps){
    other.owns_temps = false;
}

prop_abstraction& prop_abstraction::operator=(prop_abstraction&& other) noexcept{
    if(this != &other){
        release_temps();
        prop_ast = std::move(other.prop_ast);
        pv_to_fol = std::move(other.pv_to_fol);
        created_pv_ids = std::move(other.created_pv_ids);
        saved_symbol_size = other.saved_symbol_size;
        saved_rule_size = other.saved_rule_size;
        owns_temps = other.owns_temps;
        other.owns_temps = false;
    }
    return *this;
}

prop_abstraction::~prop_abstraction(){
    release_temps();
}

void prop_abstraction::release_temps(){
    if(!owns_temps || created_pv_ids.empty()) return;
    owns_temps = false;
    if(symbol_table.size() == saved_symbol_size + created_pv_ids.size() &&
       rule_table.size() == saved_rule_size + created_pv_ids.size()){
        while(rule_table.size() > saved_rule_size){
            rule_map.erase(rule_table.back());
            rule_table.pop_back();
        }
        while(symbol_table.size() > saved_symbol_size){
            symbol_map.erase(symbol_table.back().name);
            symbol_table.pop_back();
        }
    }
}

static size_t allocate_temp_pv(prop_abstraction& abs){
    size_t k = 0;
    string name;
    while(true){
        name = "__pv_" + std::to_string(k++);
        if(!symbol_map.count(name)) break;
    }
    size_t pv_id = symbol_table.size();
    symbol_map[name] = pv_id;
    symbol_table.emplace_back(name, stype::Pv);

    size_t pf_id = pre_defined_map.at("PF");
    production_rule pr(pf_id, {pv_id}, 0.0f);
    auto [it, inserted] = rule_map.insert({pr, rule_table.size()});
    if(!inserted) throw runtime_error("Failed to insert temp Pv rule");
    rule_table.push_back(it);

    abs.created_pv_ids.push_back(pv_id);
    return pv_id;
}

static u_pn fol_to_pf_rec(const node* n, prop_abstraction& abs){
    n = unwrap_p_unit(n);
    size_t pf_id = pre_defined_map.at("PF");
    size_t lp = sym_id_of("("), rp = sym_id_of(")");
    size_t neg = sym_id_of("¬"), tand = sym_id_of("∧"), tor = sym_id_of("∨");
    size_t timp = sym_id_of("⇒"), tiff = sym_id_of("⇔"), ttop = sym_id_of("⊤"), tbot = sym_id_of("⊥");

    if(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1){
            if(const auto* lf = dynamic_cast<const leaf*>(in->children[0].get())){
                if(lf->symbol_id == ttop || lf->symbol_id == tbot){
                    vu_pn ch;
                    ch.push_back(make_leaf(lf->symbol_id, lf->space));
                    return make_internal(find_rule(pf_id, {lf->symbol_id}), std::move(ch));
                }
                if(symbol_table[lf->symbol_id].type == stype::Pv){
                    vu_pn ch;
                    ch.push_back(make_leaf(lf->symbol_id, lf->space));
                    return make_internal(find_rule(pf_id, {lf->symbol_id}), std::move(ch));
                }
            }
        }
        if(in->children.size() == 3){
            const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
            const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
            if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp){
                vu_pn ch;
                ch.push_back(make_leaf(lp, l0->space));
                ch.push_back(fol_to_pf_rec(in->children[1].get(), abs));
                ch.push_back(make_leaf(rp, l2->space));
                return make_internal(find_rule(pf_id, {lp, pf_id, rp}), std::move(ch));
            }
            const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
            if(op && (op->symbol_id == tand || op->symbol_id == tor ||
                      op->symbol_id == timp || op->symbol_id == tiff)){
                vu_pn ch;
                ch.push_back(fol_to_pf_rec(in->children[0].get(), abs));
                ch.push_back(make_leaf(op->symbol_id, op->space));
                ch.push_back(fol_to_pf_rec(in->children[2].get(), abs));
                return make_internal(find_rule(pf_id, {pf_id, op->symbol_id, pf_id}), std::move(ch));
            }
        }
        if(in->children.size() == 2){
            const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
            if(op && op->symbol_id == neg){
                vu_pn ch;
                ch.push_back(make_leaf(neg, op->space));
                ch.push_back(fol_to_pf_rec(in->children[1].get(), abs));
                return make_internal(find_rule(pf_id, {neg, pf_id}), std::move(ch));
            }
        }
    }

    // Atomic relation or quantified formula: map modulo redundant parens to a Pv symbol.
    const node* key_node = unwrap_parens(n);
    size_t pv_id = static_cast<size_t>(-1);
    for(const auto& [id, fol_sub]:abs.pv_to_fol){
        if(ast_equals(fol_sub.get(), key_node, true)){ pv_id = id; break; }
    }
    if(pv_id == static_cast<size_t>(-1)){
        pv_id = allocate_temp_pv(abs);
        u_pn stored = copy_ast(key_node);
        set_leading_sp(stored.get(), 0);
        abs.pv_to_fol.emplace_back(pv_id, std::move(stored));
    }

    vu_pn ch;
    ch.push_back(make_leaf(pv_id, get_leading_sp(n)));
    return make_internal(find_rule(pf_id, {pv_id}), std::move(ch));
}

prop_abstraction to_propositional_form(const node* fol_root){
    if(!fol_root) throw runtime_error("Null formula passed to to_propositional_form");
    prop_abstraction abs;
    abs.saved_symbol_size = symbol_table.size();
    abs.saved_rule_size = rule_table.size();
    u_pn pf_ast = fol_to_pf_rec(fol_root, abs);
    abs.prop_ast = wrap_p(std::move(pf_ast), "PF");
    return abs;
}

enum class PropOp{True, False, Var, Not, And, Or, Imp, Iff};

struct PropExpr{
    PropOp op;
    size_t var_id = 0;
    shared_ptr<const PropExpr> left, right;
};

static shared_ptr<const PropExpr> ast_to_prop_expr(const node* n){
    n = unwrap_parens(unwrap_p_unit(n));
    size_t neg = sym_id_of("¬"), tand = sym_id_of("∧"), tor = sym_id_of("∨");
    size_t timp = sym_id_of("⇒"), tiff = sym_id_of("⇔"), ttop = sym_id_of("⊤"), tbot = sym_id_of("⊥");

    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(lf->symbol_id == ttop) return make_shared<PropExpr>(PropExpr{PropOp::True, 0, nullptr, nullptr});
        if(lf->symbol_id == tbot) return make_shared<PropExpr>(PropExpr{PropOp::False, 0, nullptr, nullptr});
        if(symbol_table[lf->symbol_id].type == stype::Pv)
            return make_shared<PropExpr>(PropExpr{PropOp::Var, lf->symbol_id, nullptr, nullptr});
        throw runtime_error("Unexpected leaf in propositional formula: " + symbol_table[lf->symbol_id].name);
    }

    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in) throw runtime_error("Invalid propositional AST node");
    if(in->children.size() == 1) return ast_to_prop_expr(in->children[0].get());
    if(in->children.size() == 2){
        const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
        if(op && op->symbol_id == neg)
            return make_shared<PropExpr>(PropExpr{PropOp::Not, 0, ast_to_prop_expr(in->children[1].get()), nullptr});
    }
    if(in->children.size() == 3){
        const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
        if(op){
            auto l = ast_to_prop_expr(in->children[0].get());
            auto r = ast_to_prop_expr(in->children[2].get());
            if(op->symbol_id == tand) return make_shared<PropExpr>(PropExpr{PropOp::And, 0, l, r});
            if(op->symbol_id == tor) return make_shared<PropExpr>(PropExpr{PropOp::Or, 0, l, r});
            if(op->symbol_id == timp) return make_shared<PropExpr>(PropExpr{PropOp::Imp, 0, l, r});
            if(op->symbol_id == tiff) return make_shared<PropExpr>(PropExpr{PropOp::Iff, 0, l, r});
        }
    }
    throw runtime_error("Unsupported node structure in propositional formula");
}

static void collect_pv_vars(const PropExpr* e, unordered_map<size_t, size_t>& var_to_bit){
    if(!e) return;
    if(e->op == PropOp::Var){
        if(!var_to_bit.count(e->var_id)){
            size_t idx = var_to_bit.size();
            var_to_bit[e->var_id] = idx;
        }
        return;
    }
    collect_pv_vars(e->left.get(), var_to_bit);
    collect_pv_vars(e->right.get(), var_to_bit);
}

static bool eval_prop_expr(const PropExpr* e, uint64_t mask, const unordered_map<size_t, size_t>& var_to_bit){
    switch(e->op){
        case PropOp::True: return true;
        case PropOp::False: return false;
        case PropOp::Var: return ((mask >> var_to_bit.at(e->var_id)) & 1ULL) != 0;
        case PropOp::Not: return !eval_prop_expr(e->left.get(), mask, var_to_bit);
        case PropOp::And: return eval_prop_expr(e->left.get(), mask, var_to_bit) && eval_prop_expr(e->right.get(), mask, var_to_bit);
        case PropOp::Or: return eval_prop_expr(e->left.get(), mask, var_to_bit) || eval_prop_expr(e->right.get(), mask, var_to_bit);
        case PropOp::Imp: return !eval_prop_expr(e->left.get(), mask, var_to_bit) || eval_prop_expr(e->right.get(), mask, var_to_bit);
        case PropOp::Iff: return eval_prop_expr(e->left.get(), mask, var_to_bit) == eval_prop_expr(e->right.get(), mask, var_to_bit);
    }
    return false;
}

bool is_tautology_truth_table(const node* prop_root){
    auto expr = ast_to_prop_expr(prop_root);
    unordered_map<size_t, size_t> var_to_bit;
    collect_pv_vars(expr.get(), var_to_bit);
    if(var_to_bit.size() > 24)
        throw runtime_error("Too many propositional variables (>24) for truth table; use sequent calculus");

    uint64_t total = 1ULL << var_to_bit.size();
    for(uint64_t mask=0; mask<total; ++mask){
        if(!eval_prop_expr(expr.get(), mask, var_to_bit)) return false;
    }
    return true;
}

struct Sequent{
    vector<shared_ptr<const PropExpr>> gamma;
    vector<shared_ptr<const PropExpr>> delta;
};

static bool is_axiom_sequent(const Sequent& seq){
    unordered_set<size_t> left_vars;
    for(const auto& e:seq.gamma){
        if(e->op == PropOp::False) return true;
        if(e->op == PropOp::Var) left_vars.insert(e->var_id);
    }
    for(const auto& e:seq.delta){
        if(e->op == PropOp::True) return true;
        if(e->op == PropOp::Var && left_vars.count(e->var_id)) return true;
    }
    return false;
}

static bool is_non_branching_left(PropOp op){
    return op == PropOp::Not || op == PropOp::And;
}

static bool is_non_branching_right(PropOp op){
    return op == PropOp::Not || op == PropOp::Or || op == PropOp::Imp;
}

static bool is_compound(PropOp op){
    return op != PropOp::True && op != PropOp::False && op != PropOp::Var;
}

static void strip_identities(Sequent& seq){
    vector<shared_ptr<const PropExpr>> ng, nd;
    for(const auto& e:seq.gamma) if(e->op != PropOp::True) ng.push_back(e);
    for(const auto& e:seq.delta) if(e->op != PropOp::False) nd.push_back(e);
    seq.gamma = std::move(ng);
    seq.delta = std::move(nd);
}

// Expands Gentzen LK rules. If collect_leaves == nullptr, stops immediately on first counterexample leaf.
static bool run_sequent_lk(Sequent seq, vector<Sequent>* collect_leaves){
    strip_identities(seq);
    if(is_axiom_sequent(seq)) return true;

    // Pick non-branching rule first if available, else first compound rule.
    int pick_side = 0;// 1 = gamma, 2 = delta
    size_t pick_idx = 0;
    for(size_t i=0; i<seq.gamma.size(); ++i){
        if(is_non_branching_left(seq.gamma[i]->op)){ pick_side = 1; pick_idx = i; break; }
    }
    if(pick_side == 0){
        for(size_t i=0; i<seq.delta.size(); ++i){
            if(is_non_branching_right(seq.delta[i]->op)){ pick_side = 2; pick_idx = i; break; }
        }
    }
    if(pick_side == 0){
        for(size_t i=0; i<seq.gamma.size(); ++i){
            if(is_compound(seq.gamma[i]->op)){ pick_side = 1; pick_idx = i; break; }
        }
    }
    if(pick_side == 0){
        for(size_t i=0; i<seq.delta.size(); ++i){
            if(is_compound(seq.delta[i]->op)){ pick_side = 2; pick_idx = i; break; }
        }
    }

    if(pick_side == 0){
        if(collect_leaves) collect_leaves->push_back(std::move(seq));
        return false;
    }

    if(pick_side == 1){
        auto f = seq.gamma[pick_idx];
        seq.gamma.erase(seq.gamma.begin() + static_cast<ptrdiff_t>(pick_idx));
        if(f->op == PropOp::Not){
            seq.delta.push_back(f->left);
            return run_sequent_lk(std::move(seq), collect_leaves);
        }else if(f->op == PropOp::And){
            seq.gamma.push_back(f->left);
            seq.gamma.push_back(f->right);
            return run_sequent_lk(std::move(seq), collect_leaves);
        }else if(f->op == PropOp::Or){
            Sequent b2 = seq;
            seq.gamma.push_back(f->left);
            b2.gamma.push_back(f->right);
            bool ok1 = run_sequent_lk(std::move(seq), collect_leaves);
            if(!ok1 && !collect_leaves) return false;
            bool ok2 = run_sequent_lk(std::move(b2), collect_leaves);
            return ok1 && ok2;
        }else if(f->op == PropOp::Imp){
            Sequent b2 = seq;
            seq.delta.push_back(f->left);
            b2.gamma.push_back(f->right);
            bool ok1 = run_sequent_lk(std::move(seq), collect_leaves);
            if(!ok1 && !collect_leaves) return false;
            bool ok2 = run_sequent_lk(std::move(b2), collect_leaves);
            return ok1 && ok2;
        }else{// Iff on left: (A, B, Γ ⊢ Δ) and (Γ ⊢ A, B, Δ)
            Sequent b2 = seq;
            seq.gamma.push_back(f->left);
            seq.gamma.push_back(f->right);
            b2.delta.push_back(f->left);
            b2.delta.push_back(f->right);
            bool ok1 = run_sequent_lk(std::move(seq), collect_leaves);
            if(!ok1 && !collect_leaves) return false;
            bool ok2 = run_sequent_lk(std::move(b2), collect_leaves);
            return ok1 && ok2;
        }
    }else{
        auto f = seq.delta[pick_idx];
        seq.delta.erase(seq.delta.begin() + static_cast<ptrdiff_t>(pick_idx));
        if(f->op == PropOp::Not){
            seq.gamma.push_back(f->left);
            return run_sequent_lk(std::move(seq), collect_leaves);
        }else if(f->op == PropOp::Or){
            seq.delta.push_back(f->left);
            seq.delta.push_back(f->right);
            return run_sequent_lk(std::move(seq), collect_leaves);
        }else if(f->op == PropOp::Imp){
            seq.gamma.push_back(f->left);
            seq.delta.push_back(f->right);
            return run_sequent_lk(std::move(seq), collect_leaves);
        }else if(f->op == PropOp::And){
            Sequent b2 = seq;
            seq.delta.push_back(f->left);
            b2.delta.push_back(f->right);
            bool ok1 = run_sequent_lk(std::move(seq), collect_leaves);
            if(!ok1 && !collect_leaves) return false;
            bool ok2 = run_sequent_lk(std::move(b2), collect_leaves);
            return ok1 && ok2;
        }else{// Iff on right: (A, Γ ⊢ B, Δ) and (B, Γ ⊢ A, Δ)
            Sequent b2 = seq;
            seq.gamma.push_back(f->left);
            seq.delta.push_back(f->right);
            b2.gamma.push_back(f->right);
            b2.delta.push_back(f->left);
            bool ok1 = run_sequent_lk(std::move(seq), collect_leaves);
            if(!ok1 && !collect_leaves) return false;
            bool ok2 = run_sequent_lk(std::move(b2), collect_leaves);
            return ok1 && ok2;
        }
    }
}

bool is_tautology_sequent(const node* prop_root){
    auto expr = ast_to_prop_expr(prop_root);
    return run_sequent_lk(Sequent{{}, {expr}}, nullptr);
}

static u_pn make_pf_var(size_t pv_id, size_t space = 0){
    size_t pf_id = pre_defined_map.at("PF");
    vu_pn ch;
    ch.push_back(make_leaf(pv_id, space));
    return make_internal(find_rule(pf_id, {pv_id}), std::move(ch));
}

static u_pn make_pf_const(size_t const_id, size_t space = 0){
    size_t pf_id = pre_defined_map.at("PF");
    vu_pn ch;
    ch.push_back(make_leaf(const_id, space));
    return make_internal(find_rule(pf_id, {const_id}), std::move(ch));
}

static u_pn make_pf_not(u_pn child){
    size_t pf_id = pre_defined_map.at("PF");
    size_t neg = sym_id_of("¬");
    size_t sp = get_leading_sp(child.get());
    set_leading_sp(child.get(), 0);
    vu_pn ch;
    ch.push_back(make_leaf(neg, sp));
    ch.push_back(std::move(child));
    return make_internal(find_rule(pf_id, {neg, pf_id}), std::move(ch));
}

static u_pn make_pf_bin(size_t op_id, u_pn left, u_pn right){
    size_t pf_id = pre_defined_map.at("PF");
    set_leading_sp(right.get(), 1);
    vu_pn ch;
    ch.push_back(std::move(left));
    ch.push_back(make_leaf(op_id, 1));
    ch.push_back(std::move(right));
    return make_internal(find_rule(pf_id, {pf_id, op_id, pf_id}), std::move(ch));
}

static u_pn make_pf_paren(u_pn inner){
    size_t pf_id = pre_defined_map.at("PF");
    size_t lp = sym_id_of("("), rp = sym_id_of(")");
    size_t sp = get_leading_sp(inner.get());
    set_leading_sp(inner.get(), 0);
    vu_pn ch;
    ch.push_back(make_leaf(lp, sp));
    ch.push_back(std::move(inner));
    ch.push_back(make_leaf(rp, 0));
    return make_internal(find_rule(pf_id, {lp, pf_id, rp}), std::move(ch));
}

static u_pn build_clause_pf(const Sequent& leaf_seq){
    size_t tor = sym_id_of("∨"), tbot = sym_id_of("⊥");
    unordered_set<size_t> seen_neg, seen_pos;
    vu_pn literals;

    for(const auto& e:leaf_seq.gamma){
        if(e->op == PropOp::Var && seen_neg.insert(e->var_id).second)
            literals.push_back(make_pf_not(make_pf_var(e->var_id, 0)));
    }
    for(const auto& e:leaf_seq.delta){
        if(e->op == PropOp::Var && seen_pos.insert(e->var_id).second)
            literals.push_back(make_pf_var(e->var_id, 0));
    }

    if(literals.empty()) return make_pf_const(tbot, 0);
    u_pn clause = std::move(literals[0]);
    for(size_t i=1; i<literals.size(); ++i) clause = make_pf_bin(tor, std::move(clause), std::move(literals[i]));
    return clause;
}

u_pn prop_to_cnf_sequent(const node* prop_root){
    auto expr = ast_to_prop_expr(prop_root);
    vector<Sequent> leaves;
    run_sequent_lk(Sequent{{}, {expr}}, &leaves);
    if(leaves.empty()) return wrap_p(make_pf_const(sym_id_of("⊤"), 0), "PF");

    vu_pn clauses;
    clauses.reserve(leaves.size());
    for(const Sequent& lf:leaves) clauses.push_back(build_clause_pf(lf));

    size_t tand = sym_id_of("∧"), tor = sym_id_of("∨");
    if(clauses.size() == 1) return wrap_p(std::move(clauses[0]), "PF");

    auto needs_parens_in_and = [&](const node* c){
        if(const auto* in = dynamic_cast<const Internal*>(c))
            return in->children.size() == 3 && dynamic_cast<const leaf*>(in->children[1].get()) &&
                   dynamic_cast<const leaf*>(in->children[1].get())->symbol_id == tor;
        return false;
    };

    u_pn cnf = needs_parens_in_and(clauses[0].get()) ? make_pf_paren(std::move(clauses[0])) : std::move(clauses[0]);
    for(size_t i=1; i<clauses.size(); ++i){
        u_pn rhs = needs_parens_in_and(clauses[i].get()) ? make_pf_paren(std::move(clauses[i])) : std::move(clauses[i]);
        cnf = make_pf_bin(tand, std::move(cnf), std::move(rhs));
    }
    return wrap_p(std::move(cnf), "PF");
}

static bool needs_parens_for_fol_atom(const node* fol_sub){
    const auto* in = dynamic_cast<const Internal*>(fol_sub);
    if(!in || in->children.size() != 3) return false;
    const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
    if(!l0) return false;
    return l0->symbol_id == sym_id_of("∀") || l0->symbol_id == sym_id_of("∃");
}

static u_pn make_f_paren(u_pn inner){
    size_t f_id = pre_defined_map.at("F");
    size_t lp = sym_id_of("("), rp = sym_id_of(")");
    size_t sp = get_leading_sp(inner.get());
    set_leading_sp(inner.get(), 0);
    vu_pn ch;
    ch.push_back(make_leaf(lp, sp));
    ch.push_back(std::move(inner));
    ch.push_back(make_leaf(rp, 0));
    return make_internal(find_rule(f_id, {lp, f_id, rp}), std::move(ch));
}

static u_pn undo_pf_to_f_rec(const node* n, const prop_abstraction& abs){
    n = unwrap_p_unit(n);
    size_t f_id = pre_defined_map.at("F");
    size_t lp = sym_id_of("("), rp = sym_id_of(")"), neg = sym_id_of("¬");
    size_t tand = sym_id_of("∧"), tor = sym_id_of("∨"), ttop = sym_id_of("⊤"), tbot = sym_id_of("⊥");

    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in) throw runtime_error("Expected Internal node in propositional AST");

    if(in->children.size() == 1){
        const auto* lf = dynamic_cast<const leaf*>(in->children[0].get());
        if(!lf) throw runtime_error("Invalid single-child PF node");
        if(lf->symbol_id == ttop || lf->symbol_id == tbot){
            vu_pn ch;
            ch.push_back(make_leaf(lf->symbol_id, lf->space));
            return make_internal(find_rule(f_id, {lf->symbol_id}), std::move(ch));
        }
        for(const auto& [pv_id, fol_sub]:abs.pv_to_fol){
            if(pv_id == lf->symbol_id){
                u_pn restored = copy_ast(fol_sub.get());
                set_leading_sp(restored.get(), lf->space);
                return restored;
            }
        }
        throw runtime_error("Unmapped propositional variable in undo_prop_abstraction");
    }

    if(in->children.size() == 2){
        const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
        if(op && op->symbol_id == neg){
            u_pn child = undo_pf_to_f_rec(in->children[1].get(), abs);
            if(needs_parens_for_fol_atom(child.get())) child = make_f_paren(std::move(child));
            vu_pn ch;
            ch.push_back(make_leaf(neg, op->space));
            ch.push_back(std::move(child));
            return make_internal(find_rule(f_id, {neg, f_id}), std::move(ch));
        }
    }

    if(in->children.size() == 3){
        const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
        const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
        if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp){
            vu_pn ch;
            ch.push_back(make_leaf(lp, l0->space));
            ch.push_back(undo_pf_to_f_rec(in->children[1].get(), abs));
            ch.push_back(make_leaf(rp, l2->space));
            return make_internal(find_rule(f_id, {lp, f_id, rp}), std::move(ch));
        }
        const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
        if(op && (op->symbol_id == tand || op->symbol_id == tor)){
            u_pn l = undo_pf_to_f_rec(in->children[0].get(), abs);
            u_pn r = undo_pf_to_f_rec(in->children[2].get(), abs);
            if(needs_parens_for_fol_atom(l.get())) l = make_f_paren(std::move(l));
            if(needs_parens_for_fol_atom(r.get())) r = make_f_paren(std::move(r));
            vu_pn ch;
            ch.push_back(std::move(l));
            ch.push_back(make_leaf(op->symbol_id, op->space));
            ch.push_back(std::move(r));
            return make_internal(find_rule(f_id, {f_id, op->symbol_id, f_id}), std::move(ch));
        }
    }
    throw runtime_error("Unsupported connective in prop_to_cnf_sequent output");
}

u_pn fol_to_cnf_sequent(const node* fol_root){
    prop_abstraction abs = to_propositional_form(fol_root);
    u_pn prop_cnf = prop_to_cnf_sequent(abs.prop_ast.get());
    u_pn fol_cnf = undo_pf_to_f_rec(prop_cnf.get(), abs);
    set_leading_sp(fol_cnf.get(), 0);
    return wrap_p(std::move(fol_cnf), "F");
}

vu_pn fol_to_cnf_clauses(const node* fol_root){
    prop_abstraction abs = to_propositional_form(fol_root);
    auto expr = ast_to_prop_expr(abs.prop_ast.get());
    vector<Sequent> leaves;
    run_sequent_lk(Sequent{{}, {expr}}, &leaves);
    vu_pn out;
    if(leaves.empty()){
        u_pn t = undo_pf_to_f_rec(make_pf_const(sym_id_of("⊤"), 0).get(), abs);
        out.push_back(wrap_p(std::move(t), "F"));
        return out;
    }
    for(const Sequent& lf:leaves){
        u_pn c_pf = build_clause_pf(lf);
        u_pn c_fol = undo_pf_to_f_rec(c_pf.get(), abs);
        set_leading_sp(c_fol.get(), 0);
        out.push_back(wrap_p(std::move(c_fol), "F"));
    }
    return out;
}
