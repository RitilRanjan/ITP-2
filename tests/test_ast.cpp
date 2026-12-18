#include "../src/parser.h"
#include <cassert>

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

static size_t add_placeholder(const string& name, stype t, const string& lhs){
    size_t id = add_sym(name, t);
    add_rule(pre_defined_map.at(lhs), {id}, 0.0f);
    return id;
}

static size_t def_macro(const string& nick, const string& lhs, const string& sig, const string& def_str, stype kind, float prio = 0.0f){
    size_t id = add_sym(nick, kind);
    auto [sp, toks] = lexer(sig, symbol_table, true);
    (void)sp;
    size_t rid = add_rule(pre_defined_map.at(lhs), create_production_rule_RHS(toks), prio);
    rule_to_symbol[rid] = id;
    ast_table[id] = parse_definition(def_str, pre_defined_map.at("P"));
    compute_var_summary(id);
    return id;
}

static size_t def_formula(const string& nick, const string& def_str){
    size_t id = add_sym(nick, stype::fo);
    add_rule(pre_defined_map.at("F"), {id}, 0.0f);
    ast_table[id] = parse_definition(def_str, pre_defined_map.at("P"));
    compute_var_summary(id);
    return id;
}

static void test_printing_and_metrics(){
    reset_all();
    add_var("x"); add_var("A");
    add_placeholder("t1", stype::pt, "T"); add_placeholder("t2", stype::pt, "T");

    u_pn ast = parse_definition("∀x ((x ∈ A) ⇒ (x ∈ A))", pre_defined_map.at("P"));
    assert(pretty_print_colored(ast.get(), false) == "∀x ((x ∈ A) ⇒ (x ∈ A))");
    string colored = pretty_print_colored(ast.get(), true);
    assert(colored.find("\033[") != string::npos);

    assert(subtree_size(ast.get()) > 5);
    assert(subtree_depth(ast.get()) >= 4);

    string tree_plain = format_tree(ast.get(), false);
    assert(tree_plain.find("∀") != string::npos && tree_plain.find("⇒") != string::npos);
    string tree_color = format_tree(ast.get(), true);
    assert(tree_color.find("\033[") != string::npos);
    std::cout << "[PASS] test_printing_and_metrics\n";
}

static void test_var_summary_explicit_and_implicit(){
    reset_all();
    size_t x = add_var("x"); size_t y = add_var("y"); size_t z = add_var("z"); size_t w = add_var("w");
    add_placeholder("t1", stype::pt, "T"); add_placeholder("t2", stype::pt, "T");

    // Macro D has explicit_free={y}, explicit_bound={z}
    size_t d_id = def_formula("D", "∀z (y ∈ z)");
    assert(var_table[d_id].explicit_free.count(y) && !var_table[d_id].explicit_free.count(z));
    assert(var_table[d_id].explicit_bound.count(z));

    // Macro M(t1) binds w internally and references y via D: explicit_free={t1? no, w bound, x explicit free}
    size_t m_id = def_macro("M", "F", "M(t1)", "∀w (t1 ∈ w ∧ D)", stype::rm, 0.0f);
    assert(var_table[m_id].explicit_bound.count(w));
    assert(var_table[m_id].implicit_free.count(y) && var_table[m_id].implicit_bound.count(z));

    // Outer formula using M(x) and binding x locally in part of formula
    size_t f_id = def_formula("Big", "(∀x (x = x)) ∧ M(x)");
    const var_summary& vs = var_table[f_id];
    assert(vs.explicit_free.count(x) && vs.explicit_bound.count(x));// non-mutually-exclusive!
    assert(vs.implicit_free.count(y) && vs.implicit_bound.count(w) && vs.implicit_bound.count(z));
    std::cout << "[PASS] test_var_summary_explicit_and_implicit\n";
}

static void test_substitutions_and_all_captures(){
    reset_all();
    size_t x = add_var("x"); size_t y = add_var("y"); size_t z = add_var("z"); size_t w = add_var("w");
    add_placeholder("t1", stype::pt, "T"); add_placeholder("t2", stype::pt, "T");
    def_macro("M", "F", "M(t1)", "∀w (t1 ∈ w)", stype::rm, 0.0f);
    size_t d_id = def_formula("D", "y = y");
    (void)d_id;

    // 1. Free-to-bound explicit capture: ∀y (x = y) with x -> y
    u_pn f_f2b = parse_definition("∀y (x = y)", pre_defined_map.at("P"));
    subst_result r1 = change_free_var(f_f2b.get(), x, y);
    assert(r1.satisfiability_changed && ast_to_string(r1.ast.get()) == "∀y (y = y)");

    // 2. Free-to-bound implicit capture: M(x) where M binds w, substituting x -> w
    u_pn f_imp = parse_definition("M(x)", pre_defined_map.at("P"));
    subst_result r2 = change_free_var(f_imp.get(), x, w);
    assert(r2.satisfiability_changed && ast_to_string(r2.ast.get()) == "M(w)");

    // 3. Free-variable merge: ¬(x = y) with x -> y
    u_pn f_merge = parse_definition("¬(x = y)", pre_defined_map.at("P"));
    subst_result r3 = change_free_var(f_merge.get(), x, y);
    assert(r3.satisfiability_changed && ast_to_string(r3.ast.get()) == "¬(y = y)");

    // 4. Safe free substitution: x = z with x -> y (y not bound, not free)
    u_pn f_safe = parse_definition("x = z", pre_defined_map.at("P"));
    subst_result r4 = change_free_var(f_safe.get(), x, y);
    assert(!r4.satisfiability_changed && ast_to_string(r4.ast.get()) == "y = z");

    // 5. Bound-to-free capture: ∀x (x = y) renaming bound x -> y
    u_pn f_b2f = parse_definition("∀x (x = y)", pre_defined_map.at("P"));
    subst_result r5 = change_bound_var(f_b2f.get(), x, y);
    assert(r5.satisfiability_changed && ast_to_string(r5.ast.get()) == "∀y (y = y)");

    // 6. Bound-to-free implicit capture: ∀x ((x = x) ∨ D) renaming bound x -> y
    u_pn f_b2f_imp = parse_definition("∀x ((x = x) ∨ D)", pre_defined_map.at("P"));
    subst_result r6 = change_bound_var(f_b2f_imp.get(), x, y);
    assert(r6.satisfiability_changed);

    // 7. Inner binder shadowing: ∀x ∃y ¬(x = y) renaming outer x -> y
    u_pn f_shadow = parse_definition("∀x ∃y ¬(x = y)", pre_defined_map.at("P"));
    subst_result r7 = change_bound_var(f_shadow.get(), x, y);
    assert(r7.satisfiability_changed && ast_to_string(r7.ast.get()) == "∀y ∃y ¬(y = y)");

    // 8. Safe alpha conversion: ∀x ∃y ¬(x = y) renaming bound x -> z
    subst_result r8 = change_bound_var(f_shadow.get(), x, z);
    assert(!r8.satisfiability_changed && ast_to_string(r8.ast.get()) == "∀z ∃y ¬(z = y)");

    // 9. Implicit variable throw check: D has implicit free y; trying to change y in D throws
    u_pn f_d_ref = parse_definition("D", pre_defined_map.at("P"));
    bool threw = false;
    try{ change_free_var(f_d_ref.get(), y, z); }
    catch(const runtime_error&){ threw = true; }
    assert(threw);

    // 10. Term substitution (nth occurrence & capture check)
    u_pn term_rep = parse_definition("z", pre_defined_map.at("P"));
    u_pn f_two_x = parse_definition("x = x", pre_defined_map.at("P"));
    subst_result r9 = substitute_term_for_var(f_two_x.get(), x, term_rep.get(), 2);
    assert(!r9.satisfiability_changed && ast_to_string(r9.ast.get()) == "x = z");

    u_pn term_y = parse_definition("y", pre_defined_map.at("P"));
    assert(has_term_capture(f_f2b.get(), x, term_y.get()));
    std::cout << "[PASS] test_substitutions_and_all_captures\n";
}

static void test_find_and_replace_nth_and_ordering(){
    reset_all();
    add_var("a"); add_var("b"); add_var("c");
    add_placeholder("t1", stype::pt, "T"); add_placeholder("t2", stype::pt, "T");
    auto [sp1, tok1] = lexer("t1 + t2", symbol_table, true); (void)sp1;
    add_rule(pre_defined_map.at("U"), create_production_rule_RHS(tok1), 1.0f);
    auto [sp2, tok2] = lexer("t1 * t2", symbol_table, true); (void)sp2;
    add_rule(pre_defined_map.at("U"), create_production_rule_RHS(tok2), 2.0f);

    u_pn big = parse_definition("(a + b) * (a + b) = c", pre_defined_map.at("P"));
    u_pn needle = parse_definition("a + b", pre_defined_map.at("P"));
    u_pn rep = parse_definition("c", pre_defined_map.at("P"));

    vector<ast_occurrence> occs = find_occurrences(big.get(), needle.get());
    assert(occs.size() == 2);
    assert(find_nth_occurrence(big.get(), needle.get(), 2) != nullptr);
    assert(find_nth_occurrence(big.get(), needle.get(), 3) == nullptr);

    u_pn replaced = replace_nth_occurrence(big.get(), needle.get(), rep.get(), 2);
    assert(ast_to_string(replaced.get()) == "(a + b) * (c) = c");

    // Unwrapping parens equality & strict weak ordering
    u_pn p1 = parse_definition("(a + b)", pre_defined_map.at("P"));
    assert(*p1 == *needle);
    assert((*needle < *big) != (*big < *needle));
    assert(!(*needle < *needle));
    std::cout << "[PASS] test_find_and_replace_nth_and_ordering\n";
}

int main(){
    test_printing_and_metrics();
    test_var_summary_explicit_and_implicit();
    test_substitutions_and_all_captures();
    test_find_and_replace_nth_and_ordering();
    std::cout << "All AST operation tests passed!\n";
    return 0;
}
