#include "../src/PropAbstraction.h"
#include "../src/parser.h"
#include <cassert>
#include <iostream>

static void reset_all(){
    ast_table.clear();
    rule_to_symbol.clear();
    var_table.clear();
    symbol_table.clear();
    symbol_map.clear();
    pre_defined_map.clear();
    rule_table.clear();
    rule_map.clear();
    precompute();
}

static size_t add_sym(const string& name, stype t){
    size_t id = symbol_table.size();
    symbol_map[name] = id;
    symbol_table.emplace_back(name, t);
    return id;
}

static size_t add_var(const string& name){
    size_t id = add_sym(name, stype::nv);
    add_rule(pre_defined_map.at("V"), {id}, 0.0f);
    return id;
}

static size_t add_pvar(const string& name){
    size_t id = add_sym(name, stype::Pv);
    add_rule(pre_defined_map.at("PF"), {id}, 0.0f);
    return id;
}

static size_t add_placeholder(const string& name, stype t, const string& lhs){
    size_t id = add_sym(name, t);
    add_rule(pre_defined_map.at(lhs), {id}, 0.0f);
    return id;
}

static void setup_env(){
    reset_all();
    add_var("x"); add_var("y"); add_var("z");
    add_var("A"); add_var("B"); add_var("C");
    add_pvar("p"); add_pvar("q"); add_pvar("r"); add_pvar("s");
    add_placeholder("t1", stype::pt, "T");
    add_placeholder("t2", stype::pt, "T");
}

static void test_to_propositional_form(){
    setup_env();
    size_t sym0 = symbol_table.size();
    size_t rule0 = rule_table.size();

    {
        u_pn f1 = parse_definition("(x ∈ A) ⇒ x ∈ A", pre_defined_map.at("F"));
        prop_abstraction abs1 = to_propositional_form(f1.get());
        assert(abs1.pv_to_fol.size() == 1);
        assert(abs1.created_pv_ids.size() == 1);
        assert(symbol_table[abs1.created_pv_ids[0]].type == stype::Pv);
        assert(is_tautology_truth_table(abs1.prop_ast.get()));
        assert(is_tautology_sequent(abs1.prop_ast.get()));
    }
    assert(symbol_table.size() == sym0);
    assert(rule_table.size() == rule0);

    {
        string s = "((x ∈ A) ∧ ∀x (x ∈ B)) ⇒ ((x ∈ A) ∧ ∃y (y ∈ B))";
        u_pn f2 = parse_definition(s, pre_defined_map.at("F"));
        prop_abstraction abs2 = to_propositional_form(f2.get());
        assert(abs2.pv_to_fol.size() == 3);
        assert(abs2.created_pv_ids.size() == 3);
        assert(!is_tautology_truth_table(abs2.prop_ast.get()));
        assert(!is_tautology_sequent(abs2.prop_ast.get()));
    }
    assert(symbol_table.size() == sym0);
    assert(rule_table.size() == rule0);

    {
        u_pn ft = parse_definition("⊤", pre_defined_map.at("F"));
        u_pn fb = parse_definition("⊥", pre_defined_map.at("F"));
        prop_abstraction abst = to_propositional_form(ft.get());
        prop_abstraction absb = to_propositional_form(fb.get());
        assert(abst.pv_to_fol.empty() && absb.pv_to_fol.empty());
        assert(is_tautology_truth_table(abst.prop_ast.get()));
        assert(is_tautology_sequent(abst.prop_ast.get()));
        assert(!is_tautology_truth_table(absb.prop_ast.get()));
        assert(!is_tautology_sequent(absb.prop_ast.get()));
    }
    assert(symbol_table.size() == sym0);
    assert(rule_table.size() == rule0);
    std::cout << "[PASS] test_to_propositional_form\n";
}

static void test_tautology_checkers(){
    setup_env();
    size_t pf_id = pre_defined_map.at("PF");
    size_t f_id = pre_defined_map.at("F");

    vector<pair<string, bool>> prop_cases = {
        {"⊤", true},
        {"⊥", false},
        {"¬⊥", true},
        {"¬⊤", false},
        {"p", false},
        {"p ∨ ¬p", true},
        {"p ⇒ p", true},
        {"(p ⇒ q) ⇔ (¬q ⇒ ¬p)", true},
        {"((p ⇒ q) ∧ p) ⇒ q", true},
        {"((p ⇒ q) ⇒ p) ⇒ p", true},
        {"¬(p ∧ q) ⇔ (¬p ∨ ¬q)", true},
        {"(p ⇔ q) ⇔ ((p ⇒ q) ∧ (q ⇒ p))", true},
        {"(((p ∨ q) ∧ (p ⇒ r)) ∧ (q ⇒ r)) ⇒ r", true},
        {"((p ⇒ q) ∧ (q ⇒ r)) ⇒ (p ⇒ r)", true},
        {"p ⇒ q", false},
        {"(p ∨ q) ⇒ p", false},
        {"(p ⇔ q) ⇒ (p ∧ q)", false},
        {"(((p ⇒ q) ∧ (q ⇒ r)) ∧ s) ⇒ p", false}
    };

    for(size_t i=0; i<prop_cases.size(); ++i){
        u_pn ast = parse_definition(prop_cases[i].first, pf_id);
        bool tt = is_tautology_truth_table(ast.get());
        bool seq = is_tautology_sequent(ast.get());
        assert(tt == prop_cases[i].second);
        assert(seq == prop_cases[i].second);
    }

    vector<pair<string, bool>> fol_cases = {
        {"∀x (x ∈ A) ∨ ¬(∀x (x ∈ A))", true},
        {"(((x ∈ A) ⇒ (y ∈ B)) ∧ (x ∈ A)) ⇒ (y ∈ B)", true},
        {"(∃x (x = y) ⇔ ∀z (z ∈ C)) ⇒ (∀z (z ∈ C) ⇒ ∃x (x = y))", true},
        {"((x ∈ A) ∧ (x ∈ B)) ⇒ (y ∈ A)", false},
        {"∀x (x ∈ A) ⇒ ∀y (y ∈ A)", false}
    };

    size_t sym0 = symbol_table.size();
    for(size_t i=0; i<fol_cases.size(); ++i){
        u_pn fol = parse_definition(fol_cases[i].first, f_id);
        prop_abstraction abs = to_propositional_form(fol.get());
        bool tt = is_tautology_truth_table(abs.prop_ast.get());
        bool seq = is_tautology_sequent(abs.prop_ast.get());
        assert(tt == fol_cases[i].second);
        assert(seq == fol_cases[i].second);
    }
    assert(symbol_table.size() == sym0);
    std::cout << "[PASS] test_tautology_checkers\n";
}

static void test_prop_to_cnf(){
    setup_env();
    size_t pf_id = pre_defined_map.at("PF");

    u_pn taut = parse_definition("(p ⇒ q) ∨ p", pf_id);
    u_pn taut_cnf = prop_to_cnf_sequent(taut.get());
    assert(ast_to_string(taut_cnf.get()) == "⊤");

    u_pn contra_bot = parse_definition("¬⊤", pf_id);
    u_pn contra_bot_cnf = prop_to_cnf_sequent(contra_bot.get());
    assert(ast_to_string(contra_bot_cnf.get()) == "⊥");

    u_pn contra = parse_definition("(p ∧ ¬p) ∧ (q ∨ r)", pf_id);
    u_pn contra_cnf = prop_to_cnf_sequent(contra.get());
    string contra_eq_s = "((" + ast_to_string(contra.get()) + ") ⇔ (" + ast_to_string(contra_cnf.get()) + "))";
    u_pn contra_eq = parse_definition(contra_eq_s, pf_id);
    assert(is_tautology_truth_table(contra_eq.get()));
    assert(is_tautology_sequent(contra_eq.get()));

    vector<string> exprs = {
        "p",
        "¬¬p",
        "p ⇒ q",
        "p ⇔ q",
        "¬(p ∨ q)",
        "(p ∧ q) ∨ r",
        "p ⇔ (q ⇒ r)",
        "((p ∧ q) ⇒ r) ∧ (r ⇒ (s ∨ p))"
    };

    for(size_t i=0; i<exprs.size(); ++i){
        u_pn orig = parse_definition(exprs[i], pf_id);
        u_pn cnf = prop_to_cnf_sequent(orig.get());
        string cnf_str = ast_to_string(cnf.get());
        u_pn reparsed = parse_definition(cnf_str, pf_id);
        assert(reparsed != nullptr);
        string eq_str = "(" + ast_to_string(orig.get()) + ") ⇔ (" + cnf_str + ")";
        u_pn eq = parse_definition(eq_str, pf_id);
        assert(is_tautology_truth_table(eq.get()));
        assert(is_tautology_sequent(eq.get()));
    }
    std::cout << "[PASS] test_prop_to_cnf\n";
}

static void test_fol_to_cnf(){
    setup_env();
    size_t f_id = pre_defined_map.at("F");
    size_t sym0 = symbol_table.size();
    size_t rule0 = rule_table.size();

    u_pn taut = parse_definition("((x ∈ A) ⇒ (y ∈ B)) ⇒ (¬(y ∈ B) ⇒ ¬(x ∈ A))", f_id);
    u_pn taut_cnf = fol_to_cnf_sequent(taut.get());
    vu_pn taut_clauses = fol_to_cnf_clauses(taut.get());
    assert(ast_to_string(taut_cnf.get()) == "⊤");
    assert(taut_clauses.size() == 1 && ast_to_string(taut_clauses[0].get()) == "⊤");

    u_pn bot_f = parse_definition("¬⊤", f_id);
    u_pn bot_cnf = fol_to_cnf_sequent(bot_f.get());
    vu_pn bot_clauses = fol_to_cnf_clauses(bot_f.get());
    assert(ast_to_string(bot_cnf.get()) == "⊥");
    assert(bot_clauses.size() == 1 && ast_to_string(bot_clauses[0].get()) == "⊥");

    u_pn contra = parse_definition("(x ∈ A) ∧ ¬(x ∈ A)", f_id);
    u_pn contra_cnf = fol_to_cnf_sequent(contra.get());
    vu_pn contra_clauses = fol_to_cnf_clauses(contra.get());
    assert(contra_clauses.size() == 2);
    u_pn rep_contra = parse_definition(ast_to_string(contra_cnf.get()), f_id);
    assert(rep_contra != nullptr);
    {
        string ceq_s = "(" + ast_to_string(contra.get()) + ") ⇔ (" + ast_to_string(contra_cnf.get()) + ")";
        u_pn ceq = parse_definition(ceq_s, f_id);
        prop_abstraction abs_c = to_propositional_form(ceq.get());
        assert(is_tautology_truth_table(abs_c.prop_ast.get()));
        assert(is_tautology_sequent(abs_c.prop_ast.get()));
    }

    u_pn fol1 = parse_definition("∀x (x ∈ A) ⇒ ((x ∈ B) ∧ (y ∈ B))", f_id);
    u_pn cnf1 = fol_to_cnf_sequent(fol1.get());
    vu_pn clauses1 = fol_to_cnf_clauses(fol1.get());
    assert(clauses1.size() == 2);
    string cnf1_str = ast_to_string(cnf1.get());
    u_pn cnf1_reparsed = parse_definition(cnf1_str, f_id);
    assert(cnf1_reparsed != nullptr);
    string eq1_str = "(" + ast_to_string(fol1.get()) + ") ⇔ (" + cnf1_str + ")";
    u_pn eq1 = parse_definition(eq1_str, f_id);
    {
        prop_abstraction abs1 = to_propositional_form(eq1.get());
        assert(is_tautology_truth_table(abs1.prop_ast.get()));
        assert(is_tautology_sequent(abs1.prop_ast.get()));
    }

    u_pn fol2 = parse_definition("∀x (x ∈ A) ⇔ ∃y (y ∈ B)", f_id);
    u_pn cnf2 = fol_to_cnf_sequent(fol2.get());
    vu_pn clauses2 = fol_to_cnf_clauses(fol2.get());
    assert(clauses2.size() == 2);
    string cnf2_str = ast_to_string(cnf2.get());
    u_pn cnf2_reparsed = parse_definition(cnf2_str, f_id);
    assert(cnf2_reparsed != nullptr);
    string eq2_str = "(" + ast_to_string(fol2.get()) + ") ⇔ (" + cnf2_str + ")";
    u_pn eq2 = parse_definition(eq2_str, f_id);
    {
        prop_abstraction abs2 = to_propositional_form(eq2.get());
        assert(is_tautology_truth_table(abs2.prop_ast.get()));
        assert(is_tautology_sequent(abs2.prop_ast.get()));
    }

    assert(symbol_table.size() == sym0);
    assert(rule_table.size() == rule0);
    std::cout << "[PASS] test_fol_to_cnf\n";
}

int main(){
    test_to_propositional_form();
    test_tautology_checkers();
    test_prop_to_cnf();
    test_fol_to_cnf();
    std::cout << "All PropAbstraction tests passed!\n";
    return 0;
}
