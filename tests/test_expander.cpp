#include "../src/DefinitionExpander.h"
#include <cassert>
#include <iostream>

static void reset_all(){
    raw_macro_defs.clear();
    symbol_to_rule.clear();
    ast_table.clear();
    rule_to_symbol.clear();
    var_table.clear();
    cr_patterns.clear();
    rule_slot_placeholders.clear();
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

struct MockPrompt: public expand_prompt_handler{
    vector<string> inputs;
    vector<bool> confirmations;
    size_t in_idx = 0;
    size_t conf_idx = 0;
    size_t capture_warnings_seen = 0;

    string request_placeholder_input(size_t) override{
        assert(in_idx < inputs.size());
        return inputs[in_idx++];
    }
    bool confirm_variable_capture(const string& msg) override{
        assert(msg == "it will lead to variable capture so satisfiability will be changed. Proceed?");
        ++capture_warnings_seen;
        assert(conf_idx < confirmations.size());
        return confirmations[conf_idx++];
    }
};

static void test_tab_split_distinct_and_parsing_pruning(){
    reset_all();
    add_var("a"); add_var("b"); add_var("c"); add_var("x"); add_var("y");
    add_placeholder("t1", stype::pt, "T");
    add_placeholder("dt", stype::dt, "T");// test helper only; real dt has no rule unless cR
    // Wait: remove T -> dt rule so test reflects real env! Reset cleanly:
    reset_all();
    add_var("a"); add_var("b"); add_var("c"); add_var("x"); add_var("y");
    add_placeholder("t1", stype::pt, "T");
    add_sym("dt", stype::dt);

    // Tab split check
    vps_ts tabs = split("cv\tx\t\ty");
    assert(tabs.size() == 3 && tabs[0].second == "cv" && tabs[1].second == "x" && tabs[2].second == "y");

    // Distinct placeholder forbidden in Name (allow_distinct = false), allowed in cR (allow_distinct = true)
    auto [sp, tok_bad] = lexer("foo ( dt )", symbol_table, true); (void)sp;
    bool threw = false;
    try{ create_production_rule_RHS(tok_bad, false); }catch(const runtime_error&){ threw = true; }
    assert(threw);

    // Same-object regular placeholder in Name: t1 != t1 (unwrap = false!)
    register_macro("neq_same", "F", "t1 != t1", "", stype::rs, 0.0f);
    assert(parse_definition("x != x", pre_defined_map.at("P")) != nullptr);
    for(const string& bad:{"x != y", "(x) != x"}){
        threw = false;
        try{ parse_definition(bad, pre_defined_map.at("P")); }catch(const runtime_error&){ threw = true; }
        assert(threw);
    }

    // Regular placeholder inside cR must match same object across all instances & outer t1
    register_repetition("rsame", ", t1");
    register_macro("gsame", "U", "g ( t1 rsame )", "", stype::fs, 0.0f);
    assert(parse_definition("g ( a , a , a )", pre_defined_map.at("P")) != nullptr);
    for(const string& bad:{"g ( a , b , a )", "g ( a , a , b )"}){
        threw = false;
        try{ parse_definition(bad, pre_defined_map.at("P")); }catch(const runtime_error&){ threw = true; }
        assert(threw);
    }

    // Distinct placeholder repeated within same pattern instance must match identically per instance
    register_repetition("rpair", ", dt : dt");
    register_macro("gpair", "U", "gp ( t1 rpair )", "", stype::fs, 0.0f);
    assert(parse_definition("gp ( a , b : b , c : c )", pre_defined_map.at("P")) != nullptr);
    threw = false;
    try{ parse_definition("gp ( a , b : c )", pre_defined_map.at("P")); }catch(const runtime_error&){ threw = true; }
    assert(threw);

    // origin_placeholder is ignored by ast_equals / == / <
    add_placeholder("t2", stype::pt, "T");
    size_t add_id = register_macro("add", "U", "t1 + t2", "", stype::fs, 1.0f); (void)add_id;
    u_pn ab = parse_definition("a + b", pre_defined_map.at("U"));
    u_pn ba = parse_definition("b + a", pre_defined_map.at("U"));
    const Internal* iab = dynamic_cast<const Internal*>(ab.get());
    const Internal* iba = dynamic_cast<const Internal*>(ba.get());
    assert(iab->children[0]->origin_placeholder != iba->children[2]->origin_placeholder);
    assert(ast_equals(iab->children[0].get(), iba->children[2].get(), false));
    assert(*iab->children[0] == *iba->children[2]);
    std::cout << "[PASS] test_tab_split_distinct_and_parsing_pruning\n";
}

static void test_sophisticated_example_and_unfold(){
    reset_all();
    add_var("a"); add_var("b"); add_var("c"); add_var("y"); add_var("w"); add_var("z");
    add_var("A"); add_var("B");
    add_placeholder("t1", stype::pt, "T");
    add_placeholder("t2", stype::pt, "T");
    add_placeholder("u1", stype::pu, "U");
    add_placeholder("v1", stype::pv, "V");
    add_sym("dt", stype::dt);

    register_repetition("r1", ", dt");
    register_repetition("r2", " ∧ ( dt ∈ u1 )");

    register_macro("one", "U", "one", "", stype::ts, 0.0f);
    size_t add_id = register_macro("add", "U", "t1 + t2", "", stype::fs, 1.0f);
    size_t succ_id = register_macro("succ", "U", "succ ( t1 )", "t1 + one", stype::fm, 2.0f);
    size_t pred_id = register_macro("pred", "U", "pred ( u1 )", "ι v1 ( succ ( v1 ) = u1 )", stype::fm, 2.0f);
    size_t all_in_id = register_macro("all_in", "F", "all ( t1 r1 ) ∈ u1", "( t1 ∈ u1 ) r2", stype::rm, 2.0f);
    size_t thm_id = register_macro("thm0", "F", "thm0", "a = a", stype::fo, 0.0f);

    // Precomputed O(1) 8-variant classification checks
    assert(symbol_table[symbol_map["one"]].type == stype::ts && is_term_or_term_schema(symbol_map["one"]));
    assert(symbol_table[add_id].type == stype::fs && !is_term_or_term_schema(add_id));
    assert(symbol_table[succ_id].type == stype::fm && !is_term_or_term_schema(succ_id));
    assert(symbol_table[all_in_id].type == stype::rm && !is_formula_or_formula_schema(all_in_id));
    assert(symbol_table[thm_id].type == stype::fo && is_formula_or_formula_schema(thm_id) && is_provable_formula_symbol(thm_id));

    // u1 (NonVarTermPlaceholder) rejects bare variable y in pred(y)
    bool threw = false;
    try{ parse_definition("pred ( y )", pre_defined_map.at("P")); }catch(const runtime_error&){ threw = true; }
    assert(threw);

    u_pn big = parse_definition("∀y ( ( pred ( a + one ) = y ) ⇒ all ( b , c , y ) ∈ A + B )", pre_defined_map.at("P"));

    // Step 1: fold pred -> prompts for v1; enter "a" (captured because a free in u1 = a + one!) -> say NO -> enter "z" -> safe!
    MockPrompt p1;
    p1.inputs = {"a", "z"};
    p1.confirmations = {false};
    subst_result step1 = expand_nth_macro(big.get(), pred_id, 1, &p1);
    assert(p1.capture_warnings_seen == 1);
    assert(!step1.satisfiability_changed);
    assert(ast_to_string(step1.ast.get()) ==
           "∀y ( ( ι z ( succ ( z ) = a + one ) = y ) ⇒ all ( b , c , y ) ∈ A + B )");

    // unfold verification: auto-detect macro + auto-guess z!
    assert(matches_unfolding(big.get(), step1.ast.get()));

    // Step 2: fold all_in (repetition k = 2, unrolls raw definition, parses, substitutes dt[0]=c, dt[1]=y, t1=b, u1=A+B)
    subst_result step2 = expand_nth_macro(step1.ast.get(), all_in_id, 1, nullptr);
    assert(!step2.satisfiability_changed);
    string expected2 = "∀y ( ( ι z ( succ ( z ) = a + one ) = y ) ⇒ ( b ∈ A + B ) ∧ ( c ∈ A + B ) ∧ ( y ∈ A + B ) )";
    assert(ast_to_string(step2.ast.get()) == expected2);
    assert(parse_definition(expected2, pre_defined_map.at("P")) != nullptr);
    assert(matches_unfolding(step1.ast.get(), step2.ast.get(), all_in_id, 1));

    // Also test expanding ALL nested occurrences (nth == 0) + expanding succ at nth=1 in step2
    u_pn nested = parse_definition("succ ( succ ( a ) ) = b", pre_defined_map.at("P"));
    subst_result all_succ = expand_nth_macro(nested.get(), succ_id, 0, nullptr);
    assert(!all_succ.satisfiability_changed);
    assert(ast_to_string(all_succ.ast.get()) == "a + one + one = b");
    std::cout << "[PASS] test_sophisticated_example_and_unfold\n";
}

static void test_capture_yes_and_idea_a_prompts(){
    reset_all();
    add_var("a"); add_var("x"); add_var("A");
    add_placeholder("t1", stype::pt, "T");
    add_placeholder("u1", stype::pu, "U");
    add_placeholder("v1", stype::pv, "V");
    add_placeholder("pf1", stype::pf, "F");

    register_macro("one", "U", "one", "", stype::c, 0.0f);
    register_macro("add", "U", "t1 + t2_missing", "", stype::fs, 1.0f);
    reset_all();
    add_var("a"); add_var("x"); add_var("y"); add_var("A");
    add_placeholder("t1", stype::pt, "T"); add_placeholder("t2", stype::pt, "T");
    add_placeholder("u1", stype::pu, "U");
    add_placeholder("v1", stype::pv, "V");
    add_placeholder("pf1", stype::pf, "F");
    register_macro("one", "U", "one", "", stype::c, 0.0f);
    register_macro("add", "U", "t1 + t2", "", stype::fs, 1.0f);
    size_t pred_id = register_macro("pred", "U", "pred ( u1 )", "ι v1 ( v1 + one = u1 )", stype::fm, 2.0f);

    // User enters "a" and answers YES to capture confirmation -> proceeds with satisfiability_changed = true
    u_pn f = parse_definition("pred ( a + one ) = y", pre_defined_map.at("P"));
    MockPrompt p_yes;
    p_yes.inputs = {"a"};
    p_yes.confirmations = {true};
    subst_result res_yes = expand_nth_macro(f.get(), pred_id, 1, &p_yes);
    assert(res_yes.satisfiability_changed);
    assert(ast_to_string(res_yes.ast.get()) == "ι a ( a + one = a + one ) = y");

    // Idea A: prompt creates brand-new variable "fresh_v", inline expr "a + one", and new formula schema "FreshP"
    size_t m_extra = register_macro("ext", "F", "ext ( x )", "∀v1 ( pf1 ∧ ( v1 ∈ t2 ) )", stype::fo, 0.0f);
    (void)m_extra;
    // Wait: "ext ( x )" has "x" as constant token, no placeholders -> ok; use a formula using ext(x):
    u_pn f_ext = parse_definition("ext ( x )", pre_defined_map.at("P"));
    MockPrompt p_idea_a;
    p_idea_a.inputs = {"fresh_v", "FreshP", "a + one"};
    subst_result res_a = expand_nth_macro(f_ext.get(), m_extra, 1, &p_idea_a);
    assert(!res_a.satisfiability_changed);
    assert(ast_to_string(res_a.ast.get()) == "∀fresh_v ( FreshP ∧ ( fresh_v ∈ a + one ) )");
    assert(symbol_map.count("fresh_v") && symbol_table[symbol_map["fresh_v"]].type == stype::nv);
    assert(symbol_map.count("FreshP") && symbol_table[symbol_map["FreshP"]].type == stype::fos);

    // Validation invariants: cR in Def without Name fails; pv in Name missing in Def fails
    register_repetition("r_bad", ", x");
    bool threw = false;
    try{ register_macro("bad_cr", "F", "bad_cr ( t1 )", "( t1 = x ) r_bad", stype::rm, 0.0f); }
    catch(const runtime_error&){ threw = true; }
    assert(threw);

    threw = false;
    try{ register_macro("bad_pv", "F", "bad_pv ( v1 )", "x = x", stype::rm, 0.0f); }
    catch(const runtime_error&){ threw = true; }
    assert(threw);

    // Raw cR definition is NOT parsed at register_macro time; invalid expanded def throws specific message on fold
    size_t gib_id = register_macro("gib", "F", "gib ( t1 r_bad )", "( t1 = x ) ∧ r_bad", stype::rm, 0.0f);
    u_pn gib_use = parse_definition("gib ( a , x )", pre_defined_map.at("P"));
    bool threw_parse_msg = false;
    try{ expand_nth_macro(gib_use.get(), gib_id, 1, nullptr); }
    catch(const runtime_error& e){
        threw_parse_msg = (string(e.what()) == "parsing of expanded term/formula failed");
    }
    assert(threw_parse_msg);
    std::cout << "[PASS] test_capture_yes_and_idea_a_prompts\n";
}

int main(){
    test_tab_split_distinct_and_parsing_pruning();
    test_sophisticated_example_and_unfold();
    test_capture_yes_and_idea_a_prompts();
    std::cout << "All DefinitionExpander tests passed!\n";
    return 0;
}
