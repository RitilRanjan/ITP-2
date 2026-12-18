#include "../src/Commands.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <sstream>

static void reset_all(){
    long_names.clear();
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

struct MockExpandPrompt: public expand_prompt_handler{
    vector<string> inputs;
    vector<bool> confirmations;
    size_t in_idx = 0;
    size_t conf_idx = 0;
    size_t capture_warnings = 0;

    string request_placeholder_input(size_t) override{
        assert(in_idx < inputs.size());
        return inputs[in_idx++];
    }
    bool confirm_variable_capture(const string&) override{
        ++capture_warnings;
        assert(conf_idx < confirmations.size());
        return confirmations[conf_idx++];
    }
};

static command_context make_ctx(std::ostringstream& out, expand_prompt_handler* ep = nullptr){
    command_context ctx;
    init_root_env(ctx.env_stack);
    ctx.out = &out;
    ctx.prompt_handler = ep;
    return ctx;
}

static void assert_cmd_throws(command_context& ctx, const string& line){
    bool threw = false;
    try{
        execute_command(ctx, line);
    }catch(const std::exception&){
        threw = true;
    }
    assert(threw);
}

static size_t sym_id(const string& name){
    assert(symbol_map.count(name));
    return symbol_map.at(name);
}

static void test_creation_cR_macros_and_priority_clash(){
    reset_all();
    std::ostringstream out;
    auto ctx = make_ctx(out);
    ctx.use_color = false;

    assert(execute_command(ctx, "cv x y z"));
    assert(symbol_table[sym_id("x")].type == stype::nv);
    assert(symbol_table[sym_id("y")].type == stype::nv);
    assert(symbol_table[sym_id("z")].type == stype::nv);

    assert(execute_command(ctx, "cpv px"));
    assert(execute_command(ctx, "cpt t1 t2"));
    assert(execute_command(ctx, "cpu u1"));
    assert(execute_command(ctx, "cpf f1 f2"));
    assert(execute_command(ctx, "cdv dv1"));
    assert(execute_command(ctx, "cdt dt1"));
    assert(execute_command(ctx, "cdu du1"));
    assert(execute_command(ctx, "cdf df1"));
    assert(symbol_table[sym_id("px")].type == stype::pv);
    assert(symbol_table[sym_id("t1")].type == stype::pt);
    assert(symbol_table[sym_id("u1")].type == stype::pu);
    assert(symbol_table[sym_id("f1")].type == stype::pf);
    assert(symbol_table[sym_id("dv1")].type == stype::dv);
    assert(symbol_table[sym_id("dt1")].type == stype::dt);
    assert(symbol_table[sym_id("du1")].type == stype::du);
    assert(symbol_table[sym_id("df1")].type == stype::df);

    // Duplicate name rolls back entire batch (none of fresh1/fresh2 remain).
    size_t sym_n = symbol_table.size();
    size_t rule_n = rule_table.size();
    assert_cmd_throws(ctx, "cv fresh1 x fresh2");
    assert(symbol_table.size() == sym_n);
    assert(rule_table.size() == rule_n);
    assert(!symbol_map.count("fresh1"));

    // Repetition placeholder cR: valid distinct inside pattern, nested cR rejected.
    assert(execute_command(ctx, "cR seq , dt1"));
    assert(symbol_table[sym_id("seq")].type == stype::R);
    assert(execute_command(ctx, "cR bad_r x"));
    assert_cmd_throws(ctx, "cR nested bad_r , x");

    // Reject missing nickname before quotes cleanly.
    assert_cmd_throws(ctx, "def_f \"bad_sig\"");
    reset_all();
    out.str("");
    ctx = make_ctx(out);
    assert(execute_command(ctx, "cv x y"));
    assert(execute_command(ctx, "cpt t1 t2"));
    assert(execute_command(ctx, "cdt dt1"));
    assert(execute_command(ctx, "cpf f1 f2"));
    assert(execute_command(ctx, "cR seq , dt1"));

    assert(execute_command(ctx, "def_f c_sch"));
    assert(symbol_table[sym_id("c_sch")].type == stype::ts);

    assert(execute_command(ctx, "def_f f_sch \"t1 \\oplus t2\""));
    assert(symbol_table[sym_id("f_sch")].type == stype::fs);

    assert(execute_command(ctx, "def_f id_x \"id( t1 )\" t1"));
    assert(symbol_table[sym_id("id_x")].type == stype::fm);
    assert(long_names.count(sym_id("id_x")));

    assert(execute_command(ctx, "def_f fset \"{ t1 seq }\" { t1 seq }"));
    assert(symbol_table[sym_id("fset")].type == stype::fm);
    assert(raw_macro_defs.count(sym_id("fset")));

    assert(execute_command(ctx, "def_r P_sch"));
    assert(symbol_table[sym_id("P_sch")].type == stype::fos);

    assert(execute_command(ctx, "def_r r_sch \"t1 \\sim t2\""));
    assert(symbol_table[sym_id("r_sch")].type == stype::rs);

    assert(execute_command(ctx, "def_r selfeq x = x"));
    assert(symbol_table[sym_id("selfeq")].type == stype::fo);

    assert(execute_command(ctx, "def_r neq \"t1 != t2\" ¬ ( t1 = t2 )"));
    assert(symbol_table[sym_id("neq")].type == stype::rm);

    assert(execute_command(ctx, "def_r long_eq \"reflexive law\" ∀ x ( x = x )"));
    assert(symbol_table[sym_id("long_eq")].type == stype::fo);
    assert(long_names.count(sym_id("long_eq")));

    // Priority clash resolution prompt loop on identical syntax "| t1 |".
    assert(execute_command(ctx, "def_f abs \"| t1 |\" t1"));
    vector<float> prios = {0.0f, 1.5f};// first 0.0f collides again, 1.5f succeeds
    size_t p_idx = 0;
    ctx.priority_prompter = [&](const string&, float){
        assert(p_idx < prios.size());
        return prios[p_idx++];
    };
    assert(execute_command(ctx, "def_f norm \"| t1 |\" t1"));
    assert(p_idx == 2);
    assert(rule_table[symbol_to_rule.at(sym_id("norm"))]->first.priority == 1.5f);

    std::cout << "[PASS] test_creation_cR_macros_and_priority_clash\n";
}

static void test_axioms_rules_epsilon_iota_and_df(){
    reset_all();
    std::ostringstream out;
    auto ctx = make_ctx(out);
    ctx.use_color = false;

    assert(execute_command(ctx, "cv x y z"));
    assert(execute_command(ctx, "def_r e1_ok x = x"));
    assert(execute_command(ctx, "ua e1_ok E1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("e1_ok")));

    assert(execute_command(ctx, "def_r e1_bad x = y"));
    assert(execute_command(ctx, "ua e1_bad E1"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("e1_bad")));

    assert(execute_command(ctx, "def_r zfc_ext ∀ z ( z ∈ x ⇔ z ∈ y ) ⇒ x = y"));
    assert(execute_command(ctx, "ua zfc_ext extension"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("zfc_ext")));

    // Deduction via mission+intro and ir QR1 / QR2 / PC2, plus epsilon.
    assert(execute_command(ctx, "def_r all_refl ∀ x ( x = x )"));
    assert(execute_command(ctx, "mission all_refl"));
    assert(execute_command(ctx, "intro x_all eq_all"));
    assert(execute_command(ctx, "ua eq_all E1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("all_refl")));

    // Explicit QR1 & QR2 inference rule checks
    assert(execute_command(ctx, "def_r qr1_p ( y = y ) ⇒ ( x = x )"));
    assert(execute_command(ctx, "ir qr1_p PC2 e1_ok"));
    assert(execute_command(ctx, "def_r qr1_c ( y = y ) ⇒ ∀ x ( x = x )"));
    assert(execute_command(ctx, "ir qr1_c QR1 qr1_p"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("qr1_c")));

    assert(execute_command(ctx, "def_r qr2_p ( x = x ) ⇒ ( y = y )"));
    assert(execute_command(ctx, "def_r base_yy y = y"));
    assert(execute_command(ctx, "ua base_yy E1"));
    assert(execute_command(ctx, "ir qr2_p PC2 base_yy"));
    assert(execute_command(ctx, "def_r qr2_c ( ∃ x ( x = x ) ) ⇒ ( y = y )"));
    assert(execute_command(ctx, "ir qr2_c QR2 qr2_p"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("qr2_c")));

    // Unproven premise throws.
    assert_cmd_throws(ctx, "ir all_refl PC e1_bad");

    // Prove ∃x (x = x) via Q2: ∀x (x=x) => ∃x (x=x)
    assert(execute_command(ctx, "def_r ex_refl ∃ x ( x = x )"));
    assert(execute_command(ctx, "def_r q2_step ¬ ( ∀ x ¬ ( x = x ) ⇒ ⊥ ) ⇒ ⊥"));
    assert(execute_command(ctx, "def_r q2_ax x = x ⇒ ∃ x ( x = x )"));
    assert(execute_command(ctx, "ua q2_ax Q2"));
    assert(execute_command(ctx, "ir ex_refl PC2 e1_ok q2_ax"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("ex_refl")));

    // epsilon on ex_refl -> term t_eps = ε x (x=x), formula f_eps = (t_eps = t_eps) proven!
    assert(execute_command(ctx, "epsilon ex_refl t_eps f_eps"));
    assert(symbol_table[sym_id("t_eps")].type == stype::tm);
    assert(symbol_table[sym_id("f_eps")].type == stype::fo);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("f_eps")));

    // iota setup: prove ∃x (x = y ∧ ∀z (z = y ⇒ x = z)).
    assert(execute_command(ctx, "def_r uniq_z ∀ z ( z = y ⇒ y = z )"));
    // Prove z = y => y = z using E2 on 0/1 equality? Better: (z = y) => (y = z) follows from z=y => f(z)=f(y)? No, z=y & y=y => ... wait: E2 gives (z=y & y=z)? Simpler: prove (z=y ⇒ y=z) inside mission or directly from E2 (x1=y1 & x2=y2 => ...).
    // Let's prove sym_zy: z = y => y = z via E1 (y=y), E2 (z=y ∧ y=y ⇒ z=y?), wait E2 on term x: z=y ⇒ z=y. Wait: E3 is pred! E3: (z=y ∧ y=z)? Wait: for relation (x = y) with x->z, y->y?
    // Right: R(z, y) is (z = y), substituting (z->y, y->z) is E3: (z=y ∧ y=z) ⇒ (z=y ⇒ y=z).
    // Even simpler: R(u) is (u = z): E3 with (z->y) gives z = y ⇒ (z = z ⇒ y = z)! Then with z=z (E1) and PC2 -> z = y ⇒ y = z!
    assert(execute_command(ctx, "def_r e1_zz z = z"));
    assert(execute_command(ctx, "ua e1_zz E1"));
    assert(execute_command(ctx, "def_r e3_zy z = y ⇒ ( z = z ⇒ y = z )"));
    assert(execute_command(ctx, "ua e3_zy E3"));
    assert(execute_command(ctx, "def_r imp_zy z = y ⇒ y = z"));
    assert(execute_command(ctx, "ir imp_zy PC2 e1_zz e3_zy"));
    assert(execute_command(ctx, "def_r qr_uniq ( y = y ) ⇒ ( z = y ⇒ y = z )"));
    assert(execute_command(ctx, "ir qr_uniq PC2 imp_zy"));
    assert(execute_command(ctx, "def_r qr_uniq_all ( y = y ) ⇒ ∀ z ( z = y ⇒ y = z )"));
    assert(execute_command(ctx, "ir qr_uniq_all QR1 qr_uniq"));
    assert(execute_command(ctx, "ir uniq_z PC2 base_yy qr_uniq_all"));
    assert(execute_command(ctx, "def_r wit_body y = y ∧ ∀ z ( z = y ⇒ y = z )"));
    assert(execute_command(ctx, "ir wit_body PC2 base_yy uniq_z"));
    assert(execute_command(ctx, "def_r q2_iota ( y = y ∧ ∀ z ( z = y ⇒ y = z ) ) ⇒ ∃ x ( x = y ∧ ∀ z ( z = y ⇒ x = z ) )"));
    assert(execute_command(ctx, "ua q2_iota Q2"));
    assert(execute_command(ctx, "def_r ex_iota ∃ x ( x = y ∧ ∀ z ( z = y ⇒ x = z ) )"));
    assert(execute_command(ctx, "ir ex_iota PC2 wit_body q2_iota"));

    // y is free in ex_iota so using y as bound v1 must throw and roll back!
    assert_cmd_throws(ctx, "iota ex_iota t_bad f_bad y g_bad");
    assert(!symbol_map.count("t_bad"));

    assert(execute_command(ctx, "cv w"));
    assert(execute_command(ctx, "iota ex_iota t_iota f_iota w f_equiv"));
    assert(symbol_table[sym_id("t_iota")].type == stype::tm);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("f_iota")));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("f_equiv")));

    // df removes proven flag from all environments.
    assert(execute_command(ctx, "df f_eps"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("f_eps")));

    std::cout << "[PASS] test_axioms_rules_epsilon_iota_and_df\n";
}

static void test_fold_subst_simp_normal_forms_and_auto(){
    reset_all();
    std::ostringstream out;
    MockExpandPrompt ep;
    auto ctx = make_ctx(out, &ep);

    assert(execute_command(ctx, "cv x y z"));
    assert(execute_command(ctx, "cpv px"));
    assert(execute_command(ctx, "cpt t1 t2"));
    assert(execute_command(ctx, "def_r sub \"t1 ⊆ t2\" ∀ px ( px ∈ t1 ⇒ px ∈ t2 )"));

    // fold in expr mode (explicit n=1 and all occurrences), including extra placeholder prompt for px -> z.
    ep.inputs.push_back("z");
    assert(execute_command(ctx, "def_r two_sub ( x ⊆ y ) ∧ ( y ⊆ y )"));
    assert(execute_command(ctx, "fold sub 1 two_sub two_sub_1"));
    assert(ep.in_idx == 1);
    assert(ast_to_string(ast_table.at(sym_id("two_sub_1")).get()).find("z ∈ x") != string::npos);

    // st / cb / ca
    assert(execute_command(ctx, "def_r eq_xx x = x"));
    assert(execute_command(ctx, "ua eq_xx E1"));
    assert(execute_command(ctx, "def_r both_xx ( x = x ) ∧ ( x = x )"));
    assert(execute_command(ctx, "ua both_xx E1"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("both_xx")));
    assert(execute_command(ctx, "ir both_xx PC2 eq_xx"));
    assert(execute_command(ctx, "st x y 1 both_xx one_xy"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("one_xy")));
    assert(execute_command(ctx, "st x y both_xx all_yy"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("all_yy")));
    assert(ast_to_string(ast_table.at(sym_id("all_yy")).get()) == "( y = y ) ∧ ( y = y )");

    // Capture-prone st does not propagate proven!
    assert(execute_command(ctx, "def_r ex_q ( x = x ) ⇒ ∃ y ( y = x )"));
    assert(execute_command(ctx, "ua ex_q Q2"));
    assert(execute_command(ctx, "st x y ex_q ex_q_cap"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("ex_q_cap")));

    // cb & ca
    assert(execute_command(ctx, "def_r qf ∀ x ( x = x )"));
    assert(execute_command(ctx, "mission qf"));
    assert(execute_command(ctx, "intro x_qf b_qf"));
    assert(execute_command(ctx, "ua b_qf E1"));
    assert(execute_command(ctx, "cb x y qf qf_y"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("qf_y")));
    assert(execute_command(ctx, "ca x z qf qf_z"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("qf_z")));

    // Implicit variable rejection in st & cb
    assert_cmd_throws(ctx, "def_f bad_term x ∈ y");
    assert(execute_command(ctx, "def_r has_imp x = z"));
    assert(execute_command(ctx, "def_r wrap has_imp"));
    assert_cmd_throws(ctx, "st x y wrap wrap_st");
    assert(execute_command(ctx, "def_r q_imp ∀ x ( x = x )"));
    assert(execute_command(ctx, "def_r wrap_q q_imp ∧ ( y = y )"));
    assert_cmd_throws(ctx, "cb x y wrap_q bad_cb");

    // simp_l and simp_r with biconditional and equality
    assert(execute_command(ctx, "def_r iff_rule ( x = x ) ⇔ ( y = y )"));
    assert(execute_command(ctx, "ir iff_rule PC2 eq_xx all_yy"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("iff_rule")));
    assert(execute_command(ctx, "simp_l iff_rule 1 both_xx both_simp1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("both_simp1")));
    assert(execute_command(ctx, "simp_l iff_rule both_xx both_simp_all"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("both_simp_all")));
    assert(execute_command(ctx, "simp_r iff_rule both_simp_all both_back"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("both_back")));

    // Equality-based simp_l / simp_r via imply inside a mission
    assert(execute_command(ctx, "def_r eq_goal x = y ⇒ y = x"));
    assert(execute_command(ctx, "mission eq_goal"));
    assert(execute_command(ctx, "imply h_eq g_yx"));
    assert(execute_command(ctx, "simp_l h_eq g_yx g_yy"));
    assert(ast_to_string(ast_table.at(sym_id("g_yy")).get()) == "y = y");
    assert(execute_command(ctx, "ua g_yy E1"));
    assert(execute_command(ctx, "simp_r h_eq 1 g_yy g_xy"));
    assert(ast_to_string(ast_table.at(sym_id("g_xy")).get()) == "x = y");
    assert(is_proven_anywhere(ctx.env_stack, sym_id("g_xy")));
    assert(execute_command(ctx, "def_r e3_rev x = y ⇒ ( x = x ⇒ y = x )"));
    assert(execute_command(ctx, "ua e3_rev E3"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("e3_rev")));
    assert(execute_command(ctx, "ir g_yx PC2 h_eq eq_xx e3_rev"));
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("eq_goal")));

    // cnf & dnf (with quantifier pulling and proven propagation)
    assert(execute_command(ctx, "def_r raw_q ( ∀ x ( x = x ) ) ∧ ( ∃ y ( y = z ) )"));
    assert(execute_command(ctx, "cnf raw_q raw_cnf"));
    assert(execute_command(ctx, "dnf raw_q raw_dnf"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("raw_cnf")));

    assert(execute_command(ctx, "def_r taut_prop ( ( x = y ) ⇒ ( z = y ) ) ∨ ( x = y )"));
    assert(execute_command(ctx, "ir taut_prop PC2"));
    assert(execute_command(ctx, "cnf taut_prop taut_cnf"));
    assert(execute_command(ctx, "dnf taut_prop taut_dnf"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("taut_cnf")));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("taut_dnf")));
    assert(rule_to_symbol.size() > 0);

    // auto command
    assert(execute_command(ctx, "def_r auto1 x = x"));
    assert(execute_command(ctx, "auto auto1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("auto1")));

    assert(execute_command(ctx, "def_r auto2 ( z = y ) ⇒ ∀ x ( z = y )"));
    assert(execute_command(ctx, "auto auto2"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("auto2")));

    assert(execute_command(ctx, "def_r auto3_blocked ( ∃ x ( x = y ) ⇒ ∀ z ( x = y ) ) ∧ ( y = y )"));
    assert(execute_command(ctx, "auto auto3_blocked"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("auto3_blocked")));
    assert(execute_command(ctx, "def_r auto3_ok ( ∃ x ( y = y ) ⇒ ∀ z ( y = y ) ) ∧ ( y = y )"));
    assert(execute_command(ctx, "auto auto3_ok"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("auto3_ok")));

    assert(execute_command(ctx, "def_r auto_fail x = y"));
    assert(execute_command(ctx, "auto auto_fail"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("auto_fail")));

    // Target-mode fold inside a mission
    ep.inputs.push_back("z");
    assert(execute_command(ctx, "def_r m_sub x ⊆ y"));
    assert(execute_command(ctx, "mission m_sub"));
    assert(execute_command(ctx, "fold sub 1 m_sub_unfolded"));
    assert(ctx.env_stack.back().target == sym_id("m_sub_unfolded"));
    assert(execute_command(ctx, "exit"));
    assert(ctx.env_stack.size() == 1);

    std::cout << "[PASS] test_fold_subst_simp_normal_forms_and_auto\n";
}

static void test_mission_contra_connectives_intro_exit_and_repl(){
    reset_all();
    std::ostringstream out;
    auto ctx = make_ctx(out);
    ctx.use_color = false;

    assert(execute_command(ctx, "cv x y a"));
    assert(execute_command(ctx, "def_r top_refl x = x"));

    // contra proof: prove x = x by assuming ¬(x = x) and proving ⊥ via PC2.
    assert(execute_command(ctx, "contra top_refl not_refl bot_goal"));
    assert(ctx.env_stack.size() == 2);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("not_refl")));
    assert(execute_command(ctx, "def_r real_refl x = x"));
    assert(execute_command(ctx, "ua real_refl E1"));
    assert(execute_command(ctx, "ir bot_goal PC not_refl real_refl"));
    // Proving bot_goal pops contra env and proves top_refl in root!
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("top_refl")));

    // and / or / neg+ / neg-
    assert(execute_command(ctx, "def_r p_a x = x"));
    assert(execute_command(ctx, "def_r p_b y = y"));
    assert(execute_command(ctx, "ua p_a E1"));
    assert(execute_command(ctx, "ua p_b E1"));
    assert(execute_command(ctx, "def_r conj ( x = x ) ∧ ( y = y )"));
    assert(execute_command(ctx, "ir conj PC2 p_a p_b"));
    assert(execute_command(ctx, "and conj c_left c_right"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("c_left")));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("c_right")));

    assert(execute_command(ctx, "def_r disj ( x = y ) ∨ ( y = x )"));
    assert(execute_command(ctx, "or disj d_l d_r"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("d_l")));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("d_r")));

    assert(execute_command(ctx, "neg+ p_a nn_pa"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("nn_pa")));
    assert(execute_command(ctx, "neg- nn_pa back_pa"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("back_pa")));

    // neg+ single-arg in-place on unproven root formula without dependents
    assert(execute_command(ctx, "def_r fresh_f x = y"));
    assert(execute_command(ctx, "neg+ fresh_f"));
    assert(ast_to_string(ast_table.at(sym_id("fresh_f")).get()) == "¬¬(x = y)");
    assert(execute_command(ctx, "neg- fresh_f"));
    assert(ast_to_string(ast_table.at(sym_id("fresh_f")).get()) == "x = y");

    // neg+ dependency guard: create a child formula referencing fresh_f, then in-place mod must throw!
    assert(execute_command(ctx, "def_r dep_f fresh_f"));
    assert_cmd_throws(ctx, "neg+ fresh_f");

    // split + left + right + intro (all 4 modes)
    assert(execute_command(ctx, "def_r goal_split ( ∀ x ( x = x ) ) ∧ ( y = y ∨ x = y )"));
    assert(execute_command(ctx, "mission goal_split"));
    assert(execute_command(ctx, "split s1 s2"));
    // Active child solves s1, remaining parent solves s2 (or vice versa — check target and solve both!).
    if(ctx.env_stack.back().target == sym_id("s1")){
        assert(execute_command(ctx, "intro u v_s1"));
        assert(symbol_table[sym_id("u")].type == stype::nv);
        assert(execute_command(ctx, "ua v_s1 E1"));
        // Cascaded/popped to s2 env!
        assert(ctx.env_stack.back().target == sym_id("s2"));
        assert(execute_command(ctx, "left l_branch"));
        assert(execute_command(ctx, "ua l_branch E1"));
    }else{
        assert(ctx.env_stack.back().target == sym_id("s2"));
        assert(execute_command(ctx, "left l_branch"));
        assert(execute_command(ctx, "ua l_branch E1"));
        assert(ctx.env_stack.back().target == sym_id("s1"));
        assert(execute_command(ctx, "intro u v_s1"));
        assert(execute_command(ctx, "ua v_s1 E1"));
    }
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("goal_split")));

    // right + backward ∃ intro + forward ∀ / ∃ intro
    assert(execute_command(ctx, "def_r g_or_ex ( x = y ) ∨ ( ∃ x ( x = y ) )"));
    assert(execute_command(ctx, "mission g_or_ex"));
    assert(execute_command(ctx, "right r_ex"));
    assert(execute_command(ctx, "intro y g_yy"));
    assert(execute_command(ctx, "ua g_yy E1"));
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("g_or_ex")));

    // forward ∀ intro and forward ∃ intro (creates av!)
    assert(execute_command(ctx, "def_r univ_x ∀ x ( x = x )"));
    assert(execute_command(ctx, "mission univ_x"));
    assert(execute_command(ctx, "intro x_un b_un"));
    assert(execute_command(ctx, "ua b_un E1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("univ_x")));
    assert(execute_command(ctx, "intro univ_x y univ_inst"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("univ_inst")));

    assert(execute_command(ctx, "def_r q2_wit ( y = y ) ⇒ ∃ x ( x = y )"));
    assert(execute_command(ctx, "ua q2_wit Q2"));
    assert(execute_command(ctx, "def_r ex_xy ∃ x ( x = y )"));
    assert(execute_command(ctx, "ir ex_xy PC2 p_b q2_wit"));
    assert(execute_command(ctx, "intro ex_xy av_w wit_inst"));
    assert(symbol_table[sym_id("av_w")].type == stype::av);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("wit_inst")));
    // QR1 on assumed variable av_w must fail!
    assert(execute_command(ctx, "def_r av_qr1_p ( x = x ) ⇒ ( av_w = y )"));
    assert(execute_command(ctx, "ir av_qr1_p PC2 wit_inst"));
    assert(execute_command(ctx, "def_r bad_univ ( x = x ) ⇒ ∀ a ( a = y )"));
    assert(execute_command(ctx, "ir bad_univ QR1 av_qr1_p"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("bad_univ")));

    // help / guide
    out.str("");
    assert(execute_command(ctx, "help"));
    string full_help = out.str();
    assert(full_help.find("mission") != string::npos);
    assert(full_help.find("QR1") != string::npos);
    assert(full_help.find("QR2") != string::npos);
    assert(full_help.find("save_h") != string::npos);
    assert(full_help.find("swap") != string::npos);
    assert(full_help.find("Ex:") != string::npos);
    out.str("");
    assert(execute_command(ctx, "guide fold"));
    assert(out.str().find("fold") != string::npos);
    assert(out.str().find("Args:") != string::npos);
    assert(out.str().find("Effect:") != string::npos);
    assert(!execute_command(ctx, "exit"));

    // End-to-end REPL session via std::istringstream: prove symmetry of equality x = y => y = x
    reset_all();
    std::ostringstream repl_out;
    command_context rctx;
    init_root_env(rctx.env_stack);
    rctx.out = &repl_out;
    std::istringstream script(
        "cv x y\n"
        "def_r sym x = y ⇒ y = x\n"
        "mission sym\n"
        "imply h_eq goal_yx\n"
        "def_r e1x x = x\n"
        "ua e1x E1\n"
        "def_r e3x x = y ⇒ ( x = x ⇒ y = x )\n"
        "ua e3x E3\n"
        "ir goal_yx PC2 h_eq e1x e3x\n"
        "exit\n"
    );
    run_repl(rctx, script);
    assert(rctx.env_stack.size() == 1);
    assert(is_proven_anywhere(rctx.env_stack, sym_id("sym")));

    // apply2, apply3, iff, and search tests
    reset_all();
    out.str("");
    ctx = make_ctx(out);
    assert(execute_command(ctx, "cv x y z"));
    assert(execute_command(ctx, "def_r eq_self ( x = x ) ⇔ ( x = x )"));
    assert(execute_command(ctx, "mission eq_self"));
    assert(execute_command(ctx, "iff lr rl"));
    assert(ctx.env_stack.size() == 3);
    assert(execute_command(ctx, "apply PC2"));// closes rl, back to lr
    assert(ctx.env_stack.size() == 2);
    assert(execute_command(ctx, "apply PC2"));// closes lr and root eq_self
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("eq_self")));

    // apply2 QR1 & QR2 (including fresh_var when x is free on fixed side!)
    assert(execute_command(ctx, "def_r g_qr1 ( x = x ) ⇒ ∀ x ( x = x )"));
    assert(execute_command(ctx, "mission g_qr1"));
    assert_cmd_throws(ctx, "apply2 QR1 bad_step");// x is free on fixed side (x = x), must reject 2-arg form!
    assert(execute_command(ctx, "apply2 QR1 ok_step w_qr"));// supplying fresh natural var w_qr succeeds!
    assert(execute_command(ctx, "def_r w_e1 w_qr = w_qr"));
    assert(execute_command(ctx, "ua w_e1 E1"));
    assert(execute_command(ctx, "apply PC2 w_e1"));
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sym_id("g_qr1")));

    assert(execute_command(ctx, "cv u"));
    assert(execute_command(ctx, "def_r g_qr2_ok ( ∃ u ( u = u ) ) ⇒ ( z = z )"));
    assert(execute_command(ctx, "mission g_qr2_ok"));
    assert(execute_command(ctx, "apply2 QR2 ex_step"));
    assert(execute_command(ctx, "def_r zz z = z"));
    assert(execute_command(ctx, "ua zz E1"));
    assert(execute_command(ctx, "apply PC2 zz"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("g_qr2_ok")));

    // apply3 backward Modus Ponens
    assert(execute_command(ctx, "def_r h_imp ( x = x ) ⇒ ( y = y )"));
    assert(execute_command(ctx, "def_r yy y = y"));
    assert(execute_command(ctx, "ua yy E1"));
    assert(execute_command(ctx, "ir h_imp PC2 yy"));
    assert(execute_command(ctx, "def_r g_mp y = y"));
    assert(execute_command(ctx, "mission g_mp"));
    assert(execute_command(ctx, "apply3 h_imp sub_xx"));
    assert(execute_command(ctx, "apply E1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("g_mp")));

    // search command & apply search (syllogism chaining + equality E2/E1 + budget limit)
    assert(execute_command(ctx, "def_r p"));
    assert(execute_command(ctx, "def_r q"));
    assert(execute_command(ctx, "def_r r"));
    assert(execute_command(ctx, "def_r syl ( ( p ⇒ q ) ∧ ( q ⇒ r ) ) ⇒ ( p ⇒ r )"));
    assert(execute_command(ctx, "mission syl"));
    assert(execute_command(ctx, "imply h_pq_qr g_pr"));
    assert(execute_command(ctx, "and h_pq_qr h_pq h_qr"));
    assert(execute_command(ctx, "apply search 3.0 1500"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("syl")));

    // Unprovable formula must fail gracefully within tiny budget without throwing or marking proven
    assert(execute_command(ctx, "def_r false_eq x = y"));
    assert(execute_command(ctx, "search false_eq 0.2 80"));
    assert(!is_proven_anywhere(ctx.env_stack, sym_id("false_eq")));

    std::cout << "[PASS] test_mission_contra_connectives_intro_exit_and_repl\n";
}

struct MockTheoryIo: public io_prompt_handler{
    vs filenames;
    vector<bool> confirms;
    size_t fi = 0, ci = 0;
    string request_filename(const string&) override{ return filenames[fi++]; }
    bool request_confirmation(const string&) override{ return confirms[ci++]; }
};

static void test_occ_and_formal_theories(){
    // 1. occ subcommands (fold, is, st, cb, ca, simp_l, simp_r) and non-mutation invariant
    reset_all();
    std::ostringstream out;
    auto ctx = make_ctx(out);
    ctx.use_color = false;
    assert(execute_command(ctx, "cv x y z"));
    assert(execute_command(ctx, "cpt pt1 pt2"));
    assert(execute_command(ctx, "def_r neq \"pt1 ≠ pt2\" ¬ ( pt1 = pt2 )"));
    assert(execute_command(ctx, "def_r dbl x ≠ x ⇔ x ≠ x"));
    assert(execute_command(ctx, "def_r eqxy x = y"));
    assert(execute_command(ctx, "def_r both ( x = x ) ∧ ( x = y )"));
    assert(execute_command(ctx, "def_r qf ∀ x ( x = y )"));
    assert(execute_command(ctx, "def_r eq_id x = y"));
    assert(execute_command(ctx, "def_r imp_xy ( x = y ) ⇒ ( x = y )"));
    assert(execute_command(ctx, "ir imp_xy PC2"));

    size_t pre_hist = ctx.undo_history.size();
    out.str("");
    assert(execute_command(ctx, "occ fold neq dbl"));
    assert(out.str().find("Found 2 occurrence(s):") != string::npos);
    assert(out.str().find("[1:") != string::npos && out.str().find("[2:") != string::npos);

    out.str("");
    assert(execute_command(ctx, "occ st x both"));
    assert(out.str().find("Found 3 occurrence(s):") != string::npos);

    out.str("");
    assert(execute_command(ctx, "occ cb x qf"));
    assert(out.str().find("Found 1 occurrence(s):") != string::npos);

    out.str("");
    assert(execute_command(ctx, "occ ca x qf"));
    assert(out.str().find("Found 1 occurrence(s):") != string::npos);

    assert(execute_command(ctx, "def_r sym_sch"));
    assert(execute_command(ctx, "def_r uses_sch sym_sch ∧ sym_sch"));
    out.str("");
    assert(execute_command(ctx, "occ is uses_sch sym_sch"));
    assert(out.str().find("Found 2 occurrence(s):") != string::npos);

    assert(execute_command(ctx, "def_r iff_id ( x = y ) ⇔ ( x = y )"));
    assert(execute_command(ctx, "ir iff_id PC2"));
    pre_hist = ctx.undo_history.size();
    out.str("");
    assert(execute_command(ctx, "occ simp_l iff_id both"));
    assert(out.str().find("Found 1 occurrence(s):") != string::npos);
    assert(ctx.undo_history.size() == pre_hist);

    // Command feedback message checks (including expanded output after fold and red command in hint)
    out.str("");
    assert(execute_command(ctx, "fold neq 2 dbl dbl_exp"));
    assert(out.str().find("Expanded 'neq' into 'dbl_exp'") != string::npos);
    assert(out.str().find("≠") != string::npos && out.str().find("¬") != string::npos &&
           out.str().find("x = x") != string::npos);

    ctx.game.active = true;
    ctx.game.hints = {"Declare variable with 'cv w'."};
    ctx.game.next_hint_idx = 0;
    ctx.use_color = true;
    out.str("");
    assert(execute_command(ctx, "hint"));
    assert(out.str().find("\033[1;31m'cv w'\033[0;32m") != string::npos);
    assert(out.str().find("Hint ") == string::npos);
    ctx.game.active = false;
    ctx.use_color = false;

    // 2. Theory isolation: FOL rejects ∈, extension, PA1; PA supports 0, S, PA1, PA2, PA_ind and rejects extension
    long_names.clear(); raw_macro_defs.clear(); symbol_to_rule.clear(); ast_table.clear();
    rule_to_symbol.clear(); var_table.clear(); cr_patterns.clear(); rule_slot_placeholders.clear();
    symbol_table.clear(); symbol_map.clear(); pre_defined_map.clear(); rule_table.clear(); rule_map.clear();
    precompute(FormalTheory::FOL);
    {
        auto fctx = make_ctx(out);
        assert(execute_command(fctx, "cv x"));
        assert_cmd_throws(fctx, "def_r bad x ∈ x");
        assert(execute_command(fctx, "def_r refl x = x"));
        assert_cmd_throws(fctx, "ua refl extension");
        assert_cmd_throws(fctx, "ua refl PA1");
        assert(execute_command(fctx, "ua refl E1"));
    }

    // 3. Theory-specific save/load and save_h/load_h
    namespace fs = std::filesystem;
    fs::remove_all("build/test_theory_states");
    fs::remove_all("build/test_theory_hist");
    long_names.clear(); raw_macro_defs.clear(); symbol_to_rule.clear(); ast_table.clear();
    rule_to_symbol.clear(); var_table.clear(); cr_patterns.clear(); rule_slot_placeholders.clear();
    symbol_table.clear(); symbol_map.clear(); pre_defined_map.clear(); rule_table.clear(); rule_map.clear();
    precompute(FormalTheory::PA);
    {
        auto pctx = make_ctx(out);
        MockTheoryIo io;
        io.confirms = {true, true};
        io.filenames = {"pa_snap", "pa_hist"};
        pctx.io_handler = &io;
        pctx.state_dir = "build/test_theory_states";
        pctx.history_dir = "build/test_theory_hist";
        assert(execute_command(pctx, "cv x"));
        assert(execute_command(pctx, "def_r p1 ¬ ( S x = 0 )"));
        assert(execute_command(pctx, "ua p1 PA1"));
        assert(is_proven_anywhere(pctx.env_stack, sym_id("p1")));
        assert(execute_command(pctx, "save"));
        assert(execute_command(pctx, "save_h"));
    }

    // Switching to FOL must reject loading PA state or PA history!
    long_names.clear(); raw_macro_defs.clear(); symbol_to_rule.clear(); ast_table.clear();
    rule_to_symbol.clear(); var_table.clear(); cr_patterns.clear(); rule_slot_placeholders.clear();
    symbol_table.clear(); symbol_map.clear(); pre_defined_map.clear(); rule_table.clear(); rule_map.clear();
    precompute(FormalTheory::FOL);
    {
        auto fctx = make_ctx(out);
        MockTheoryIo io;
        io.confirms = {true, true};
        io.filenames = {"pa_snap", "pa_hist"};
        fctx.io_handler = &io;
        fctx.state_dir = "build/test_theory_states";
        fctx.history_dir = "build/test_theory_hist";
        assert_cmd_throws(fctx, "load");
        assert_cmd_throws(fctx, "load_h");
    }
    fs::remove_all("build/test_theory_states");
    fs::remove_all("build/test_theory_hist");

    std::cout << "[PASS] test_occ_and_formal_theories\n";
}

static void test_do_and_reorganise(){
    long_names.clear(); raw_macro_defs.clear(); symbol_to_rule.clear(); ast_table.clear();
    rule_to_symbol.clear(); var_table.clear(); cr_patterns.clear(); rule_slot_placeholders.clear();
    symbol_table.clear(); symbol_map.clear(); pre_defined_map.clear(); rule_table.clear(); rule_map.clear();
    precompute(FormalTheory::ZFC);

    std::ostringstream out;
    auto ctx = make_ctx(out);
    namespace fs = std::filesystem;
    ctx.perm_bin.swap_file_path = "build/test_reorg_swap.bin";
    fs::remove(ctx.perm_bin.swap_file_path);

    // 1. Predefined symbol cannot be deleted
    assert_cmd_throws(ctx, "do =");

    // 2. Create vars, placeholders, macros, cR, and formulas
    assert(execute_command(ctx, "cv x y v_unused"));
    assert(execute_command(ctx, "cpt t1"));
    assert(execute_command(ctx, "cdv dv1"));
    assert(execute_command(ctx, "def_r refl_x x = x"));
    assert(execute_command(ctx, "ua refl_x E1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("refl_x")));

    // x is referenced by refl_x's AST & rule -> do x must fail and report both counts
    bool caught_dep = false;
    try{
        execute_command(ctx, "do x");
    }catch(const std::exception& e){
        caught_dep = true;
        string msg = e.what();
        assert(msg.find("object dependency count =") != string::npos);
        assert(msg.find("production rule dependency count =") != string::npos);
    }
    assert(caught_dep);

    // 3. Long macro with custom stype::ot signature token
    assert(execute_command(ctx, "def_f myop \"my_uniq_tok t1\" t1"));
    assert(symbol_map.count("myop"));
    assert(symbol_map.count("my_uniq_tok"));

    // 4. Self-referential cR placeholder has 0 external dependencies -> can be deleted
    assert(execute_command(ctx, "cR r_tmp , x"));
    assert(symbol_map.count("r_tmp"));
    assert(execute_command(ctx, "do r_tmp"));
    assert(!symbol_map.count("r_tmp"));

    // 5. Delete distinct placeholder dv1, unused variable v_unused, proven formula refl_x, and long macro myop
    assert(execute_command(ctx, "do dv1"));
    assert(!symbol_map.count("dv1"));
    assert(execute_command(ctx, "do v_unused"));
    assert(!symbol_map.count("v_unused"));
    assert(execute_command(ctx, "do refl_x"));
    assert(!symbol_map.count("refl_x"));
    assert(!is_proven_anywhere(ctx.env_stack, 0));
    assert(execute_command(ctx, "do myop"));
    assert(!symbol_map.count("myop"));
    assert(!symbol_map.count("my_uniq_tok"));// orphaned stype::ot cleaned up!

    // 6. Undo restores myop + my_uniq_tok, and undo again restores refl_x with proven status
    assert(execute_command(ctx, "undo"));
    assert(symbol_map.count("myop"));
    assert(symbol_map.count("my_uniq_tok"));
    assert(execute_command(ctx, "undo"));
    assert(symbol_map.count("refl_x"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("refl_x")));

    // Redo re-deletes refl_x
    assert(execute_command(ctx, "redo"));
    assert(!symbol_map.count("refl_x"));

    // 7. Assumed variable, mission target, and parent formula cannot be deleted
    assert(execute_command(ctx, "def_r ex_y ∃ y ( y = y )"));
    assert(execute_command(ctx, "intro ex_y y_assumed eq_y"));
    assert_cmd_throws(ctx, "do y_assumed");
    assert(execute_command(ctx, "def_r goal_r x = x"));
    assert(execute_command(ctx, "mission goal_r"));
    assert_cmd_throws(ctx, "do goal_r");
    assert(execute_command(ctx, "contra eq_y not_eq bot_f"));
    assert_cmd_throws(ctx, "do eq_y");   // parent_prove
    assert_cmd_throws(ctx, "do bot_f");  // target
    assert(execute_command(ctx, "exit"));
    assert(execute_command(ctx, "exit"));

    // 8. Swap something to disk, then run reorganise -> compacts tombstones, clears bins & swap, blocks undo
    assert(execute_command(ctx, "swap 1"));
    assert(fs::exists(ctx.perm_bin.swap_file_path));
    size_t pre_sym_sz = symbol_table.size();
    size_t pre_rule_sz = rule_table.size();
    assert(execute_command(ctx, "reorganise"));
    assert(symbol_table.size() < pre_sym_sz);
    assert(rule_table.size() < pre_rule_sz);
    for(size_t s = 0; s < symbol_table.size(); ++s) assert(!symbol_table[s].name.empty());
    for(size_t r = 0; r < rule_table.size(); ++r) assert(rule_table[r] != rule_map.end());
    assert(ctx.perm_bin.ram_stack.empty());
    assert(ctx.perm_bin.swapped_out_count == 0);
    assert(ctx.temp_bin.stack.empty());
    assert(!fs::exists(ctx.perm_bin.swap_file_path));
    assert(ctx.undo_history.empty());
    assert(ctx.history_cursor == 0);
    assert_cmd_throws(ctx, "undo");

    // Live objects still work after compaction!
    assert(symbol_map.count("goal_r"));
    assert(execute_command(ctx, "ua goal_r E1"));
    assert(is_proven_anywhere(ctx.env_stack, sym_id("goal_r")));

    std::cout << "[PASS] test_do_and_reorganise\n";
}

int main(){
    test_creation_cR_macros_and_priority_clash();
    test_axioms_rules_epsilon_iota_and_df();
    test_fold_subst_simp_normal_forms_and_auto();
    test_mission_contra_connectives_intro_exit_and_repl();
    test_occ_and_formal_theories();
    test_do_and_reorganise();
    std::cout << "ALL_COMMAND_TESTS_PASSED\n";
    return 0;
}
