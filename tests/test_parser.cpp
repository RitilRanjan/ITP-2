#include "../src/parser.h"
#include <cassert>

static void reset_globals(){
    symbol_table.clear();
    symbol_map.clear();
    pre_defined_map.clear();
    rule_table.clear();
    rule_map.clear();
    precompute();
}

static size_t add_symbol(const string& name, stype t){
    size_t id = symbol_table.size();
    symbol_map[name] = id;
    symbol_table.emplace_back(name, t);
    return id;
}

static size_t add_var(const string& name){
    size_t id = add_symbol(name, stype::nv);
    add_rule(pre_defined_map.at("V"), {id}, 0.0f);
    return id;
}

static size_t register_macro_rule(const string& lhs_name, const string& signature, float priority = 0.0f){
    auto [spaces, tokens] = lexer(signature, symbol_table, true);
    (void)spaces;
    return add_rule(pre_defined_map.at(lhs_name), create_production_rule_RHS(tokens), priority);
}

static size_t register_repetition(const string& rep_name, const string& pattern){
    size_t r_id = add_symbol(rep_name, stype::R);
    add_rule(r_id, {}, 0.0f);
    auto [spaces, pat_tokens] = lexer(pattern, symbol_table, true);
    (void)spaces;
    vs_t rec_rhs = {r_id};
    vs_t pat_rhs = create_production_rule_RHS(pat_tokens);
    rec_rhs.insert(rec_rhs.end(), pat_rhs.begin(), pat_rhs.end());
    add_rule(r_id, rec_rhs, 0.0f);
    return r_id;
}

static const Internal* as_internal(const node* n){
    const auto* in = dynamic_cast<const Internal*>(n);
    assert(in != nullptr);
    return in;
}

static const leaf* as_leaf(const node* n){
    const auto* lf = dynamic_cast<const leaf*>(n);
    assert(lf != nullptr);
    return lf;
}

static const leaf* unwrap_to_leaf(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        assert(in->children.size() == 1);
        n = in->children[0].get();
    }
    return as_leaf(n);
}

static const Internal* unwrap_to_rule(const node* n, size_t target_rule_id){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->rule_id == target_rule_id) return in;
        if(in->children.size() == 1) n = in->children[0].get();
        else break;
    }
    return nullptr;
}

static void test_basic_fol_and_hilbert(){
    reset_globals();
    add_var("x"); add_var("y"); add_var("A");
    add_symbol("t1", stype::pt); add_symbol("t2", stype::pt);

    string f1 = "∀x (x ∈ A ⇒ x ∈ A)";
    assert(ast_to_string(parse_definition(f1, pre_defined_map.at("P")).get()) == f1);

    string f2 = "  ε  x   ( x ∈ A ∧ x = y )";
    assert(ast_to_string(parse_definition(f2, pre_defined_map.at("P")).get()) == f2);

    string f3 = "ι x (x ∈ A)";
    assert(ast_to_string(parse_definition(f3, pre_defined_map.at("P")).get()) == f3);
    std::cout << "[PASS] test_basic_fol_and_hilbert\n";
}

static void test_priority_and_left_associativity(){
    reset_globals();
    add_var("a"); add_var("b"); add_var("c");
    add_symbol("t1", stype::pt); add_symbol("t2", stype::pt);

    size_t r_plus = register_macro_rule("U", "t1 + t2", 1.0f);
    size_t r_minus = register_macro_rule("U", "t1 - t2", 1.0f);
    size_t r_mul = register_macro_rule("U", "t1 * t2", 2.0f);

    u_pn ast_prec = parse_definition("a + b * c", pre_defined_map.at("P"));
    assert(ast_to_string(ast_prec.get()) == "a + b * c");
    const Internal* top_plus = unwrap_to_rule(ast_prec.get(), r_plus);
    assert(top_plus != nullptr && top_plus->children.size() == 3);
    assert(unwrap_to_leaf(top_plus->children[0].get())->symbol_id == symbol_map["a"]);
    assert(unwrap_to_rule(top_plus->children[2].get(), r_mul) != nullptr);

    u_pn ast_prec2 = parse_definition("a * b + c", pre_defined_map.at("P"));
    const Internal* top_plus2 = unwrap_to_rule(ast_prec2.get(), r_plus);
    assert(top_plus2 != nullptr && unwrap_to_rule(top_plus2->children[0].get(), r_mul) != nullptr);

    u_pn ast_assoc = parse_definition("a - b - c", pre_defined_map.at("P"));
    assert(ast_to_string(ast_assoc.get()) == "a - b - c");
    const Internal* top_minus = unwrap_to_rule(ast_assoc.get(), r_minus);
    assert(top_minus != nullptr && unwrap_to_rule(top_minus->children[0].get(), r_minus) != nullptr);
    assert(unwrap_to_leaf(top_minus->children[2].get())->symbol_id == symbol_map["c"]);
    std::cout << "[PASS] test_priority_and_left_associativity\n";
}

static void test_repetition_and_combined_stress_example(){
    reset_globals();
    add_var("a"); add_var("b"); add_var("c");
    add_symbol("t1", stype::pt); add_symbol("t2", stype::pt);

    size_t r_minus = register_macro_rule("U", "t1 - t2", 1.0f);
    size_t r_mul = register_macro_rule("U", "t1 * t2", 2.0f);
    register_repetition("r1", ", t1");
    size_t r_fn = register_macro_rule("U", "f(t1 r1)", 0.0f);
    size_t r_set = register_macro_rule("U", "{t1 r1}", 0.0f);

    for(const string& expr:{"{a}", "{a, b}", "{a, b, c, a}"}){
        u_pn ast = parse_definition(expr, pre_defined_map.at("P"));
        assert(ast_to_string(ast.get()) == expr && unwrap_to_rule(ast.get(), r_set) != nullptr);
    }

    string stress = "f(a - b * c - a, a)";
    u_pn ast = parse_definition(stress, pre_defined_map.at("P"));
    assert(ast_to_string(ast.get()) == stress);

    const Internal* fn_node = unwrap_to_rule(ast.get(), r_fn);
    assert(fn_node != nullptr && fn_node->children.size() == 5);
    assert(as_leaf(fn_node->children[0].get())->symbol_id == symbol_map["f"]);

    const Internal* outer_minus = unwrap_to_rule(fn_node->children[2].get(), r_minus);
    assert(outer_minus != nullptr);
    const Internal* inner_minus = unwrap_to_rule(outer_minus->children[0].get(), r_minus);
    assert(inner_minus != nullptr && unwrap_to_rule(inner_minus->children[2].get(), r_mul) != nullptr);
    assert(as_internal(fn_node->children[3].get())->children.size() == 3);
    std::cout << "[PASS] test_repetition_and_combined_stress_example\n";
}

static void test_duplicate_rules_and_recursive_macro(){
    reset_globals();
    add_var("x"); add_var("y");
    add_symbol("t1", stype::pt); add_symbol("t2", stype::pt);

    size_t r_abs = register_macro_rule("U", "| t1 |", 1.0f);
    register_macro_rule("U", "| t1 |", 2.0f);
    u_pn ast_dup = parse_definition("| x |", pre_defined_map.at("P"));
    assert(ast_to_string(ast_dup.get()) == "| x |" && unwrap_to_rule(ast_dup.get(), r_abs) != nullptr);

    register_macro_rule("U", "s(t1)", 3.0f);
    register_macro_rule("U", "t1 + t2", 1.0f);
    string rec = "s(x) + y = s(x + y)";
    assert(ast_to_string(parse_definition(rec, pre_defined_map.at("P")).get()) == rec);
    std::cout << "[PASS] test_duplicate_rules_and_recursive_macro\n";
}

static void test_exceptions_and_invalid_inputs(){
    reset_globals();
    add_var("a");
    add_symbol("t1", stype::pt); add_symbol("t2", stype::pt);
    register_macro_rule("U", "t1 - t2", 1.0f);

    for(const string& bad:{"", "(a", "a -", "- a", "a )", "unknown_sym", "a \" b", "\xFF"}){
        bool threw = false;
        try{ parse_definition(bad, pre_defined_map.at("P")); }
        catch(const runtime_error&){ threw = true; }
        assert(threw && "Expected exception on invalid input");
    }
    std::cout << "[PASS] test_exceptions_and_invalid_inputs\n";
}

int main(){
    test_basic_fol_and_hilbert();
    test_priority_and_left_associativity();
    test_repetition_and_combined_stress_example();
    test_duplicate_rules_and_recursive_macro();
    test_exceptions_and_invalid_inputs();
    std::cout << "All parser tests passed!\n";
    return 0;
}
