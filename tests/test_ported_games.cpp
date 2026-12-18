#include "../src/GameMode.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <vector>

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

struct MockPortedExpandPrompt: public expand_prompt_handler{
    vs inputs;
    size_t idx = 0;
    string request_placeholder_input(size_t) override{
        if(idx >= inputs.size()) throw runtime_error("Missing mocked prompt input");
        return inputs[idx++];
    }
    bool confirm_variable_capture(const string&) override{ return true; }
};

struct LevelSolution{
    vs cmds;
    vs prompts;
};

static void assert_cmd_fails(command_context& ctx, const string& cmd){
    bool threw = false;
    try{ execute_command(ctx, cmd); }catch(const std::exception&){ threw = true; }
    assert(threw);
}

static void verify_locks(){
    std::ostringstream sink;
    {
        auto lvls = load_game_levels("games", "basics_of_itp");
        assert(lvls.size() == 22);
        reset_all();
        command_context ctx;
        ctx.out = &sink;
        ctx.use_color = false;
        setup_game_level(ctx, lvls[0], false);
        assert(execute_command(ctx, "cv x y"));
        assert(execute_command(ctx, "def_r xy x = x"));
        assert_cmd_fails(ctx, "mission xy");
        assert_cmd_fails(ctx, "ua xy E2");
    }
    {
        auto lvls = load_game_levels("games", "advanced_repl_commands");
        assert(lvls.size() == 19);
        reset_all();
        command_context ctx;
        ctx.out = &sink;
        ctx.use_color = false;
        setup_game_level(ctx, lvls[14], false);
        assert(execute_command(ctx, "def_r tmp p ⇒ p"));
        assert_cmd_fails(ctx, "auto tmp");
    }
    {
        auto lvls = load_game_levels("games", "set_theory");
        assert(lvls.size() == 15);
        reset_all();
        command_context ctx;
        ctx.out = &sink;
        ctx.use_color = false;
        setup_game_level(ctx, lvls[0], false);
        assert(execute_command(ctx, "cv x"));
        assert(execute_command(ctx, "def_r tmp x = x"));
        assert_cmd_fails(ctx, "ua tmp choice");
        assert_cmd_fails(ctx, "search tmp 1.0 100");
        assert_cmd_fails(ctx, "ir tmp QR1 tmp");
    }
    {
        auto lvls = load_game_levels("games", "natural_number_game");
        assert(lvls.size() == 8);
        assert(lvls[0].theory == FormalTheory::PA);
        reset_all();
        command_context ctx;
        ctx.out = &sink;
        ctx.use_color = false;
        setup_game_level(ctx, lvls[0], false);
        assert(execute_command(ctx, "cv x y"));
        assert(execute_command(ctx, "def_r tmp ∀ x ∀ y ( S x = S y ⇒ x = y )"));
        assert_cmd_fails(ctx, "ua tmp PA2");
    }
}

static void verify_all_levels_in_game(const string& game_name, const vector<LevelSolution>& sols){
    vector<GameLevel> lvls = load_game_levels("games", game_name);
    assert(lvls.size() == sols.size());
    for(size_t i=0; i<lvls.size(); ++i){
        reset_all();
        std::ostringstream sink;
        MockPortedExpandPrompt ep;
        ep.inputs = sols[i].prompts;
        command_context ctx;
        ctx.out = &sink;
        ctx.use_color = false;
        setup_game_level(ctx, lvls[i], false);
        ctx.prompt_handler = &ep;
        for(const string& cmd:sols[i].cmds){
            assert(execute_command(ctx, cmd));
        }
        assert(ep.idx == ep.inputs.size());
        assert(is_level_cleared(lvls[i], ctx));
    }
}

int main(){
    verify_locks();

    vector<LevelSolution> basics = {
        {{"cv x", "def_r goal x = x", "ua goal E1"}, {}},
        {{"cv x", "def_r goal S x = S x", "ua goal E1"}, {}},
        {{"cv x y", "def_r goal x = y ⇒ S x = S y", "ua goal E2"}, {}},
        {{"cv x y z", "def_r goal ( x = y ∧ x = z ) ⇒ ( x ∈ x ⇒ y ∈ z )", "ua goal E3"}, {}},
        {{"cv x y", "def_r e3 ( x = y ∧ x = y ) ⇒ ( x ∈ x ⇒ y ∈ y )", "ua e3 E3", "def_r goal x = y ⇒ ( x ∈ x ⇒ y ∈ y )", "ir goal PC2 e3"}, {}},
        {{"cv x y z", "def_r zz z = z", "ua zz E1", "def_r goal ( x = y ∧ y = z ) ⇒ ( ( x = x ∨ y = z ) ⇒ ( x = y ∨ z = z ) )", "ir goal PC2 zz"}, {}},
        {{"cv x y", "def_r xx x = x", "ua xx E1", "def_r e3 x = y ⇒ ( x = x ⇒ y = x )", "ua e3 E3", "def_r goal x = y ⇒ y = x", "ir goal PC2 xx e3"}, {}},
        {{"cv x y z", "def_r xx x = x", "ua xx E1", "def_r e3 ( x = x ∧ y = z ) ⇒ ( x = y ⇒ x = z )", "ua e3 E3", "def_r goal ( x = y ∧ y = z ) ⇒ x = z", "ir goal PC2 xx e3"}, {}},
        {{"cv x y", "def_r goal ( ∀ x ( x = x ) ) ⇒ y = y", "ua goal Q1"}, {}},
        {{"cv x", "def_r xx x = x", "ua xx E1", "def_r q2 x = x ⇒ ∃ x ( x = x )", "ua q2 Q2", "def_r goal ∃ x ( x = x )", "ir goal PC2 xx q2"}, {}},
        {{"cv x y", "def_r yy y = y", "ua yy E1", "def_r p1 x = x ⇒ y = y", "ir p1 PC2 yy", "def_r goal x = x ⇒ ∀ y ( y = y )", "ir goal QR1 p1"}, {}},
        {{"cv x y", "def_r xx x = x", "ua xx E1", "def_r p1 y = y ⇒ x = x", "ir p1 PC2 xx", "def_r goal ( ∃ y ( y = y ) ) ⇒ x = x", "ir goal QR2 p1"}, {}},
        {{"cv x y H L", "def_r f1 ( ∀ y ( y ∈ H ⇒ y ∈ L ) ) ⇒ ( x ∈ H ⇒ x ∈ L )", "ua f1 Q1", "def_r f2 ( x ∈ H ⇒ x ∈ L ) ⇒ ∃ x ( x ∈ H ⇒ x ∈ L )", "ua f2 Q2", "def_r goal ( ∀ y ( y ∈ H ⇒ y ∈ L ) ) ⇒ ∃ x ( x ∈ H ⇒ x ∈ L )", "ir goal PC2 f1 f2"}, {}},
        {{"cv x y", "def_r yy y = y", "ua yy E1", "def_r f2 y = y ⇒ ( ¬ ( x ∈ x ) ∨ x ∈ x )", "ir f2 PC2", "def_r f3 y = y ⇒ ∀ x ( ¬ ( x ∈ x ) ∨ x ∈ x )", "ir f3 QR1 f2", "def_r goal ∀ x ( ¬ ( x ∈ x ) ∨ x ∈ x )", "ir goal PC2 yy f3"}, {}},
        {{"cv x H A L", "def_r q1h ( ∀ x ( x ∈ H ⇒ x ∈ A ) ) ⇒ ( x ∈ H ⇒ x ∈ A )", "ua q1h Q1", "def_r q1a ( ∀ x ( x ∈ A ⇒ x ∈ L ) ) ⇒ ( x ∈ A ⇒ x ∈ L )", "ua q1a Q1", "def_r body ( ( ∀ x ( x ∈ H ⇒ x ∈ A ) ) ∧ ( ∀ x ( x ∈ A ⇒ x ∈ L ) ) ) ⇒ ( x ∈ H ⇒ x ∈ L )", "ir body PC2 q1h q1a", "def_r goal ( ( ∀ x ( x ∈ H ⇒ x ∈ A ) ) ∧ ( ∀ x ( x ∈ A ⇒ x ∈ L ) ) ) ⇒ ∀ x ( x ∈ H ⇒ x ∈ L )", "ir goal QR1 body"}, {}},
        {{"def_r f1 ( ∀ x ( x ∈ y ) ) ⇒ ( x ∈ y )", "ua f1 Q1", "def_r f2 ( x ∈ y ) ⇒ ∃ y ( x ∈ y )", "ua f2 Q2", "def_r f3 ( ∀ x ( x ∈ y ) ) ⇒ ∃ y ( x ∈ y )", "ir f3 PC2 f1 f2", "def_r f4 ( ∀ x ( x ∈ y ) ) ⇒ ∀ x ∃ y ( x ∈ y )", "ir f4 QR1 f3", "def_r f5 ( ∃ y ∀ x ( x ∈ y ) ) ⇒ ∀ x ∃ y ( x ∈ y )", "ir f5 QR2 f4", "def_r goal ∀ x ∃ y ( x ∈ y )", "ir goal PC2 theorem_1 f5"}, {}},
        {{"cv x", "def_r neq \"pt1 ≠ pt2\" ¬ ( pt1 = pt2 )", "def_r base x ≠ x ⇔ x ≠ x", "ir base PC2", "fold neq 2 base goal"}, {}},
        {{"cv x y z", "def_r uniq_at \"UniqAt pt1\" ∃ pv1 ( pv1 = pt1 ∧ ∀ pv2 ( pv2 = pv1 ⇒ pv2 = pt1 ) )", "def_r base UniqAt x ⇔ UniqAt x", "ir base PC2", "fold uniq_at 2 base goal"}, {"y", "z"}},
        {{"cv x", "def_f add_2 \"add_2 pt1\" S S pt1", "def_r base add_2 x = S S x ⇔ add_2 x = S S x", "ir base PC2", "fold add_2 2 base goal"}, {}},
        {{"cv x", "def_r same_self \"same_self pt1\" pt1 = pt1", "def_r base same_self x ⇔ same_self x", "ir base PC2", "fold same_self 2 base goal"}, {}},
        {{"cv x y", "def_r sx S x = S x", "ua sx E1", "def_r q2 ( S x = S x ) ⇒ ∃ y ( S y = S x )", "ua q2 Q2", "def_r ex_s ∃ y ( S y = S x )", "ir ex_s PC2 sx q2", "epsilon ex_s t_eps f_eps"}, {}},
        {{"cv x y z w", "def_r yy y = y", "ua yy E1", "def_r zz z = z", "ua zz E1", "def_r e3 z = y ⇒ ( z = z ⇒ y = z )", "ua e3 E3", "def_r imp_zy z = y ⇒ y = z", "ir imp_zy PC2 zz e3", "def_r p_qr1 y = y ⇒ ( z = y ⇒ y = z )", "ir p_qr1 PC2 imp_zy", "def_r q_all y = y ⇒ ∀ z ( z = y ⇒ y = z )", "ir q_all QR1 p_qr1", "def_r all_z ∀ z ( z = y ⇒ y = z )", "ir all_z PC2 yy q_all", "def_r body y = y ∧ ∀ z ( z = y ⇒ y = z )", "ir body PC2 yy all_z", "def_r q2 ( y = y ∧ ∀ z ( z = y ⇒ y = z ) ) ⇒ ∃ x ( x = y ∧ ∀ z ( z = y ⇒ x = z ) )", "ua q2 Q2", "def_r ex_u ∃ x ( x = y ∧ ∀ z ( z = y ⇒ x = z ) )", "ir ex_u PC2 body q2", "iota ex_u t_iota f_iota w f_equiv"}, {}},
    };

    vector<LevelSolution> adv = {
        {{"cv x", "def_f t1 S x", "def_r goal S x = S x", "ua goal E1"}, {}},
        {{"cv x y z", "def_r goal ( x = y ∧ y = z ) ⇒ x = z", "mission goal", "imply h_conj sub_xz", "def_r xx x = x", "ua xx E1", "def_r e3 ( x = x ∧ y = z ) ⇒ ( x = y ⇒ x = z )", "ua e3 E3", "apply PC2 h_conj xx e3"}, {}},
        {{"cv x y", "def_r goal ( x = y ) ⇒ ¬ ( x ≠ x )", "mission goal", "imply h_eq sub_neq", "fold neq", "def_r xx x = x", "ua xx E1", "apply PC2 xx"}, {}},
        {{"def_r goal ( ¬ p ⇒ p ) ⇒ p", "mission goal", "imply hyp_imp target_p", "contra target_p hyp_np bot_g", "apply PC2 hyp_imp hyp_np"}, {}},
        {{"cv x y", "def_r goal ( ∀ x ( x = x ) ) ⇒ y = y", "mission goal", "imply hyp_all g_yy", "intro hyp_all y out_yy", "apply PC2 out_yy"}, {}},
        {{"def_r goal p ⇒ ¬ ¬ p", "mission goal", "imply hp target_nnp", "neg+ hp nnp", "apply PC2 nnp"}, {}},
        {{"cv x y", "def_r g_qr ( x = x ) ⇒ ∀ y ( y = y )", "mission g_qr", "apply2 QR1 step", "def_r yy y = y", "ua yy E1", "apply PC2 yy", "def_r g_mp ( p ⇒ q ) ⇒ ( p ⇒ q )", "mission g_mp", "imply h_pq sub_pq", "mission sub_pq", "imply h_p sub_q", "apply3 h_pq need_p", "apply PC2 h_p"}, {}},
        {{"def_r goal ( p ⇔ q ) ⇒ ( ( p ∨ r ) ⇔ ( q ∨ r ) )", "mission goal", "imply h_iff sub_iff", "def_r refl_q ( q ∨ r ) ⇔ ( q ∨ r )", "ir refl_q PC2", "simp_r h_iff 1 refl_q solved", "apply PC2 solved"}, {}},
        {{"def_r goal ( p ∧ q ) ⇒ ( p ∨ q )", "mission goal", "imply h_pq sub_disj", "and h_pq hp hq", "left sub_p", "apply PC2 hp"}, {}},
        {{"def_r goal p ⇒ ( q ⇒ ( p ∧ q ) )", "mission goal", "imply hp g1", "mission g1", "imply hq g_and", "split g_p g_q", "apply PC2 hq", "apply PC2 hp"}, {}},
        {{"def_r goal p ⇔ p", "mission goal", "iff fwd bwd", "apply PC2", "apply PC2"}, {}},
        {{"def_r goal ( p ⇒ ( q ⇒ r ) ) ⇒ ( ( p ∧ q ) ⇒ r )", "mission goal", "imply h1 g1", "mission g1", "imply h2 g_r", "and h2 hp hq", "apply PC2 h1 hp hq"}, {}},
        {{"cv x y", "def_r sch Psi x ⇒ Psi x", "ir sch PC2", "def_r eqx \"eqx pt1\" pt1 = y", "is sch Psi eqx goal"}, {}},
        {{"cv x y z", "def_r goal ( y = y ) ∧ ( ( ∃ x ( y = y ) ) ⇒ ∀ z ( y = y ) )", "auto goal"}, {}},
        {{"def_r goal ( ( p ⇒ q ) ∧ ( q ⇒ r ) ) ⇒ ( p ⇒ r )", "mission goal", "imply h g_pr", "and h hpq hqr", "search g_pr 3.0 1500"}, {}},
        {{"cv x y", "def_r goal ( ∀ x ( x = x ) ) ⇒ ∀ y ( y = y )", "mission goal", "imply h_allx g_ally", "cb x y h_allx h_ally", "apply PC2 h_ally"}, {}},
        {{"cv x y", "def_r lem Phi ⇒ Phi", "ir lem PC2", "def_r eqxy x = y", "is lem Phi eqxy mid", "fold eqxy mid goal"}, {}},
        {{"cv x y", "def_r goal x = y ⇒ ( S x = S x ⇒ S x = S y )", "mission goal", "imply h_xy g_imp", "def_r taut S x = S x ⇒ S x = S x", "ir taut PC2", "simp_l h_xy 4 taut solved", "apply PC2 solved"}, {}},
        {{"def_r xx x = x", "ua xx E1", "def_r yy y = y", "ua yy E1", "def_r zz z = z", "ua zz E1", "def_r e3a x = y ⇒ ( x = x ⇒ y = x )", "ua e3a E3", "def_r e3b y = x ⇒ ( y = y ⇒ x = y )", "ua e3b E3", "def_r sym_xy ( x = y ) ⇔ ( y = x )", "ir sym_xy PC2 xx yy e3a e3b", "def_r e3c y = z ⇒ ( y = y ⇒ z = y )", "ua e3c E3", "def_r e3d z = y ⇒ ( z = z ⇒ y = z )", "ua e3d E3", "def_r sym_yz ( y = z ) ⇔ ( z = y )", "ir sym_yz PC2 yy zz e3c e3d", "simp_l sym_xy H1 m1", "simp_l sym_yz m1 m2", "def_r goal ( z = y ) ⇔ ( y = x )", "ir goal PC2 m2"}, {}},
    };

    vector<LevelSolution> set_th = {
        {{"cv x A B", "def_r goal ( ∀ x ( x ∈ A ⇔ x ∈ B ) ) ⇒ A = B", "ua goal extension"}, {}},
        {{"cv v3 A", "cpt pt1 pt2", "def_r sub \"pt1 ⊆ pt2\" ∀ v3 ( v3 ∈ pt1 ⇒ v3 ∈ pt2 )", "def_r goal A ⊆ A", "mission goal", "fold sub sub_exp", "intro x step", "apply PC2"}, {}},
        {{"mission goal", "imply h_conj g_ac", "and h_conj h_ab h_bc", "fold subset 1 h_ab ab_exp", "fold subset 1 h_bc bc_exp", "fold subset", "intro u g_u", "intro ab_exp u ab_u", "intro bc_exp u bc_u", "apply PC2 ab_u bc_u"}, {}},
        {{"mission goal", "imply h_conj g_eq", "and h_conj h_ab h_ba", "fold subset 1 h_ab ab_f", "fold subset 1 h_ba ba_f", "cv u", "def_r lemma ∀ u ( u ∈ A ⇔ u ∈ B )", "mission lemma", "intro w w_iff", "intro ab_f w w_ab", "intro ba_f w w_ba", "apply PC2 w_ab w_ba", "def_r ext ( ∀ u ( u ∈ A ⇔ u ∈ B ) ) ⇒ A = B", "ua ext extension", "apply PC2 lemma ext"}, {}},
        {{"cv B", "def_r ex_b ∃ B ∀ x ( x ∈ B ⇔ ( x ∈ A ∧ x ∈ C ) )", "ua ex_b specification", "epsilon ex_b S_cap prop_cap", "def_r goal S_cap ⊆ A", "mission goal", "fold subset sub_goal", "fold S_cap 1", "intro u g_u", "intro prop_cap u u_cap", "apply PC2 u_cap"}, {}},
        {{"def_r goal ∄ A ∀ B ( B ∈ A )", "mission goal", "fold nexists sub_ex", "contra sub_ex ant1 bot1", "neg- ant1 ex_u", "intro ex_u W univ_w", "def_r ex_r ∃ B ∀ x ( x ∈ B ⇔ ( x ∈ W ∧ ¬ ( x ∈ x ) ) )", "ua ex_r specification", "intro ex_r R def_r_all", "intro def_r_all R r_self", "intro univ_w R r_in_w", "apply PC2 r_self r_in_w"}, {}},
        {{"cv B A x", "def_r ex_s ∃ A ∀ x ( x ∈ A ⇔ ( x ∈ B ∧ ¬ ( x = x ) ) )", "ua ex_s specification", "intro ex_s S all_s", "def_r goal ∃ A ∀ x ( x ∉ A )", "mission goal", "intro S g2", "mission g2", "intro y g3", "fold notin", "intro all_s y sy", "def_r ey y = y", "ua ey E1", "apply PC2 sy ey"}, {}},
        {{"def_r goal ∅ ⊆ A", "mission goal", "fold subseteq sub_goal", "intro x_new g2", "intro thm_empty x_new lem1", "fold notin 1 lem1 lem1_neg", "apply PC2 lem1_neg"}, {}},
        {{"cv X Y z", "def_r goal { A , B } = { B , A }", "def_r ext ( ∀ z ( z ∈ { A , B } ⇔ z ∈ { B , A } ) ) ⇒ { A , B } = { B , A }", "ua ext extension", "def_r eqv ∀ z ( z ∈ { A , B } ⇔ z ∈ { B , A } )", "mission eqv", "intro w_new g2", "intro pair_prop_AB w_new p_ab", "intro pair_prop_BA w_new p_ba", "apply PC2 p_ab p_ba", "ir goal PC2 eqv ext"}, {}},
        {{"def_f singleton \"{ pt1 }\" { pt1 , pt1 }", "cv x", "def_r goal ∀ x ( x = A ⇔ x ∈ { A } )", "mission goal", "intro y g2", "fold singleton", "intro pair_prop_AA y py", "apply PC2 py"}, {}},
        {{"cv A B", "def_r goal ∀ A ∀ B ( B ∈ A ⇒ B ⊆ ⋃ A )", "mission goal", "intro x g2", "mission g2", "intro y g3", "imply hyx gsub", "fold subset", "intro z gz", "imply hzy gzun", "intro union_prop x ux", "intro ux z uxz", "def_r q2 ( z ∈ y ∧ y ∈ x ) ⇒ ∃ u ( z ∈ u ∧ u ∈ x )", "ua q2 Q2", "apply PC2 hyx hzy q2 uxz"}, {}},
        {{"cpt bu1 bu2", "def_f bunion \"bu1 ∪ bu2\" ⋃ { bu1 , bu2 }", "def_r lem1 ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A )", "mission lem1", "intro z g2", "fold bunion", "def_r q1_ux ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )", "ua q1_ux Q1", "def_r ux ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )", "ir ux PC2 thm_union q1_ux", "intro ux z uz", "intro thm_pair A p1", "def_r q1_p2 ( ∀ y ∀ w ( w ∈ { A , y } ⇔ ( w = A ∨ w = y ) ) ) ⇒ ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )", "ua q1_p2 Q1", "def_r p2 ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )", "ir p2 PC2 p1 q1_p2", "intro p2 A pA", "intro p2 u pu", "intro thm_empty z ez", "fold notin 1 ez ez_neg", "def_r ea A = A", "ua ea E1", "def_r ez_eq z = z", "ua ez_eq E1", "def_r q2 ( z ∈ A ∧ A ∈ { A , ∅ } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } )", "ua q2 Q2", "def_r e3a ( z = z ∧ u = A ) ⇒ ( z ∈ u ⇒ z ∈ A )", "ua e3a E3", "def_r e3v ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 )", "ua e3v E3", "def_r imp_e3 z = z ⇒ ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )", "ir imp_e3 PC2 e3v", "def_r imp_e3_all z = z ⇒ ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )", "ir imp_e3_all QR1 imp_e3", "def_r e3v_all ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )", "ir e3v_all PC2 ez_eq imp_e3_all", "def_r q1_e3 ( ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) ) ) ⇒ ( ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ ) )", "ua q1_e3 Q1", "def_r e3b ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ )", "ir e3b PC2 e3v_all q1_e3", "def_r p1_imp ( z ∈ u ∧ u ∈ { A , ∅ } ) ⇒ z ∈ A", "ir p1_imp PC2 pu ez_neg ez_eq e3a e3b", "def_r p2_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } ) ) ⇒ z ∈ A", "ir p2_ex QR2 p1_imp", "apply PC2 uz pA ea q2 p2_ex", "def_r ext ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A ) ) ⇒ A ∪ ∅ = A", "ua ext extension", "def_r goal A ∪ ∅ = A", "ir goal PC2 lem1 ext"}, {}},
        {{"def_r lem1 ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A )", "mission lem1", "intro z g2", "fold bunion", "def_r q1_uab ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )", "ua q1_uab Q1", "def_r uab_all ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )", "ir uab_all PC2 thm_union q1_uab", "intro uab_all z uab", "def_r q1_uba ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )", "ua q1_uba Q1", "def_r uba_all ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )", "ir uba_all PC2 thm_union q1_uba", "intro uba_all z uba", "def_r eu u = u", "ua eu E1", "def_r e3vv ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 )", "ua e3vv E3", "def_r imp_2 u = u ⇒ ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )", "ir imp_2 PC2 e3vv", "def_r imp_2q u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )", "ir imp_2q QR1 imp_2", "def_r e3vv2 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )", "ir e3vv2 PC2 eu imp_2q", "def_r imp_1 u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )", "ir imp_1 PC2 e3vv2", "def_r imp_1q u = u ⇒ ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )", "ir imp_1q QR1 imp_1", "def_r e3vv1 ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )", "ir e3vv1 PC2 eu imp_1q", "def_r q1_ab1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )", "ua q1_ab1 Q1", "def_r e3_ab1 ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )", "ir e3_ab1 PC2 e3vv1 q1_ab1", "def_r q1_ab2 ( ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } ) )", "ua q1_ab2 Q1", "def_r e3a ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } )", "ir e3a PC2 e3_ab1 q1_ab2", "def_r q2a ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )", "ua q2a Q2", "def_r fwd ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )", "ir fwd PC2 eu pair_comm e3a q2a", "def_r fwd_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , B } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )", "ir fwd_ex QR2 fwd", "def_r q2c ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )", "ua q2c Q2", "def_r q1_ba1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )", "ua q1_ba1 Q1", "def_r e3_ba1 ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )", "ir e3_ba1 PC2 e3vv1 q1_ba1", "def_r q1_ba2 ( ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } ) )", "ua q1_ba2 Q1", "def_r e3d ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } )", "ir e3d PC2 e3_ba1 q1_ba2", "def_r bwd2 ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )", "ir bwd2 PC2 eu pair_comm_sym e3d q2c", "def_r same_bwd ( ∃ u ( z ∈ u ∧ u ∈ { B , A } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )", "ir same_bwd QR2 bwd2", "apply PC2 uab uba fwd_ex same_bwd", "def_r ext ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A ) ) ⇒ A ∪ B = B ∪ A", "ua ext extension", "def_r goal A ∪ B = B ∪ A", "ir goal PC2 lem1 ext"}, {}},
        {{"cdt dt1", "cR r_comma , dt1", "cR r_u ∪ { dt1 }", "def_f roster \"{ pt1 r_comma }\" { pt1 } r_u", "def_r goal { A , B , C } = { A } ∪ { B } ∪ { C }", "mission goal", "fold roster goal_exp", "apply E1"}, {}},
        {{"cpt bi1 bi2", "def_f binter \"bi1 ∩ bi2\" { w ∈ bi1 | w ∈ bi2 }", "def_r lem1 ∀ x ( x ∈ A ∩ ∅ ⇔ x ∈ ∅ )", "mission lem1", "intro z gz", "fold binter", "intro thm_sb_cap z cz", "intro thm_empty z ez", "fold notin 1 ez ez_neg", "apply PC2 cz ez_neg", "def_r ext ( ∀ x ( x ∈ A ∩ ∅ ⇔ x ∈ ∅ ) ) ⇒ A ∩ ∅ = ∅", "ua ext extension", "def_r goal A ∩ ∅ = ∅", "ir goal PC2 lem1 ext"}, {}},
    };

    vector<LevelSolution> nng = {
        {{"cv x", "def_r goal ¬ ( S x = 0 )", "ua goal PA1"}, {}},
        {{"cv x y", "def_r goal S x = S y ⇒ x = y", "ua goal PA2"}, {}},
        {{"cv x", "def_r b 0 = 0", "ua b E1", "def_r s1 S x = S x", "ua s1 E1", "def_r step x = x ⇒ S x = S x", "ir step PC2 s1", "def_r qr_in 0 = 0 ⇒ ( x = x ⇒ S x = S x )", "ir qr_in PC2 step", "def_r qr_all 0 = 0 ⇒ ∀ x ( x = x ⇒ S x = S x )", "ir qr_all QR1 qr_in", "def_r all_step ∀ x ( x = x ⇒ S x = S x )", "ir all_step PC2 b qr_all", "def_r ind ( 0 = 0 ∧ ∀ x ( x = x ⇒ S x = S x ) ) ⇒ ∀ x ( x = x )", "ua ind PA_ind", "def_r goal ∀ x ( x = x )", "ir goal PC2 b all_step ind"}, {}},
        {{"cv x y", "def_r z0 0 = 0", "ua z0 E1", "def_r base 0 = 0 ∨ ∃ y ( 0 = S y )", "ir base PC2 z0", "def_r sx_eq S x = S x", "ua sx_eq E1", "def_r q2 S x = S x ⇒ ∃ y ( S x = S y )", "ua q2 Q2", "def_r ex_sx ∃ y ( S x = S y )", "ir ex_sx PC2 sx_eq q2", "def_r step ( x = 0 ∨ ∃ y ( x = S y ) ) ⇒ ( S x = 0 ∨ ∃ y ( S x = S y ) )", "ir step PC2 ex_sx", "def_r qr_in 0 = 0 ⇒ ( ( x = 0 ∨ ∃ y ( x = S y ) ) ⇒ ( S x = 0 ∨ ∃ y ( S x = S y ) ) )", "ir qr_in PC2 step", "def_r qr_all 0 = 0 ⇒ ∀ x ( ( x = 0 ∨ ∃ y ( x = S y ) ) ⇒ ( S x = 0 ∨ ∃ y ( S x = S y ) ) )", "ir qr_all QR1 qr_in", "def_r all_step ∀ x ( ( x = 0 ∨ ∃ y ( x = S y ) ) ⇒ ( S x = 0 ∨ ∃ y ( S x = S y ) ) )", "ir all_step PC2 z0 qr_all", "def_r ind ( ( 0 = 0 ∨ ∃ y ( 0 = S y ) ) ∧ ∀ x ( ( x = 0 ∨ ∃ y ( x = S y ) ) ⇒ ( S x = 0 ∨ ∃ y ( S x = S y ) ) ) ) ⇒ ∀ x ( x = 0 ∨ ∃ y ( x = S y ) )", "ua ind PA_ind", "def_r goal ∀ x ( x = 0 ∨ ∃ y ( x = S y ) )", "ir goal PC2 base all_step ind"}, {}},
        {{"cv x y v1 v2", "def_r z0 0 = 0", "ua z0 E1", "def_r ns0 ¬ ( S 0 = 0 )", "ua ns0 PA1", "def_r vv1 v1 = v1", "ua vv1 E1", "def_r e3v v1 = v2 ⇒ ( v1 = v1 ⇒ v2 = v1 )", "ua e3v E3", "def_r sym_v v1 = v2 ⇒ v2 = v1", "ir sym_v PC2 vv1 e3v", "def_r sv_in 0 = 0 ⇒ ( v1 = v2 ⇒ v2 = v1 )", "ir sv_in PC2 sym_v", "def_r sv_q2 0 = 0 ⇒ ∀ v2 ( v1 = v2 ⇒ v2 = v1 )", "ir sv_q2 QR1 sv_in", "def_r sym2 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )", "ir sym2 PC2 z0 sv_q2", "def_r sv_in2 0 = 0 ⇒ ∀ v2 ( v1 = v2 ⇒ v2 = v1 )", "ir sv_in2 PC2 sym2", "def_r sv_q1 0 = 0 ⇒ ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )", "ir sv_q1 QR1 sv_in2", "def_r sym_all ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )", "ir sym_all PC2 z0 sv_q1", "def_r q1_s1 ( ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 ) ) ⇒ ∀ v2 ( 0 = v2 ⇒ v2 = 0 )", "ua q1_s1 Q1", "def_r s1 ∀ v2 ( 0 = v2 ⇒ v2 = 0 )", "ir s1 PC2 sym_all q1_s1", "def_r q1_s2 ( ∀ v2 ( 0 = v2 ⇒ v2 = 0 ) ) ⇒ ( 0 = S 0 ⇒ S 0 = 0 )", "ua q1_s2 Q1", "def_r s2 0 = S 0 ⇒ S 0 = 0", "ir s2 PC2 s1 q1_s2", "def_r base ¬ ( 0 = S 0 )", "ir base PC2 ns0 s2", "def_r p2b S x = S S x ⇒ x = S x", "ua p2b PA2", "def_r step ¬ ( x = S x ) ⇒ ¬ ( S x = S S x )", "ir step PC2 p2b", "def_r qr_in 0 = 0 ⇒ ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )", "ir qr_in PC2 step", "def_r qr_all 0 = 0 ⇒ ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )", "ir qr_all QR1 qr_in", "def_r all_step ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )", "ir all_step PC2 z0 qr_all", "def_r ind ( ¬ ( 0 = S 0 ) ∧ ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) ) ) ⇒ ∀ x ¬ ( x = S x )", "ua ind PA_ind", "def_r goal ∀ x ¬ ( x = S x )", "ir goal PC2 base all_step ind"}, {}},
        {{"def_r z0 0 = 0", "ua z0 E1", "def_r q1_bz ( ∀ x ( x + 0 = x ) ) ⇒ ( 0 + 0 = 0 )", "ua q1_bz Q1", "def_r base 0 + 0 = 0", "ir base PC2 add_zero q1_bz", "def_r q1_s1 ( ∀ x ∀ y ( x + S y = S ( x + y ) ) ) ⇒ ∀ y ( 0 + S y = S ( 0 + y ) )", "ua q1_s1 Q1", "def_r s1 ∀ y ( 0 + S y = S ( 0 + y ) )", "ir s1 PC2 add_succ q1_s1", "intro s1 x sx", "def_r q1_c1 ( ∀ x ∀ y ( x = y ⇒ S x = S y ) ) ⇒ ∀ y ( ( 0 + x ) = y ⇒ S ( 0 + x ) = S y )", "ua q1_c1 Q1", "def_r c1 ∀ y ( ( 0 + x ) = y ⇒ S ( 0 + x ) = S y )", "ir c1 PC2 succ_cong q1_c1", "intro c1 x c2", "def_r q1_t1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 + S x ) = y ∧ y = z ) ⇒ ( 0 + S x ) = z )", "ua q1_t1 Q1", "def_r t1 ∀ y ∀ z ( ( ( 0 + S x ) = y ∧ y = z ) ⇒ ( 0 + S x ) = z )", "ir t1 PC2 trans_eq q1_t1", "def_r q1_t2 ( ∀ y ∀ z ( ( ( 0 + S x ) = y ∧ y = z ) ⇒ ( 0 + S x ) = z ) ) ⇒ ∀ z ( ( ( 0 + S x ) = S ( 0 + x ) ∧ S ( 0 + x ) = z ) ⇒ ( 0 + S x ) = z )", "ua q1_t2 Q1", "def_r t2 ∀ z ( ( ( 0 + S x ) = S ( 0 + x ) ∧ S ( 0 + x ) = z ) ⇒ ( 0 + S x ) = z )", "ir t2 PC2 t1 q1_t2", "def_r q1_t3 ( ∀ z ( ( ( 0 + S x ) = S ( 0 + x ) ∧ S ( 0 + x ) = z ) ⇒ ( 0 + S x ) = z ) ) ⇒ ( ( ( 0 + S x ) = S ( 0 + x ) ∧ S ( 0 + x ) = S x ) ⇒ ( 0 + S x ) = S x )", "ua q1_t3 Q1", "def_r t3 ( ( 0 + S x ) = S ( 0 + x ) ∧ S ( 0 + x ) = S x ) ⇒ ( 0 + S x ) = S x", "ir t3 PC2 t2 q1_t3", "def_r step ( 0 + x = x ) ⇒ ( 0 + S x = S x )", "ir step PC2 sx c2 t3", "def_r qr_in 0 = 0 ⇒ ( ( 0 + x = x ) ⇒ ( 0 + S x = S x ) )", "ir qr_in PC2 step", "def_r qr_all 0 = 0 ⇒ ∀ x ( ( 0 + x = x ) ⇒ ( 0 + S x = S x ) )", "ir qr_all QR1 qr_in", "def_r all_step ∀ x ( ( 0 + x = x ) ⇒ ( 0 + S x = S x ) )", "ir all_step PC2 z0 qr_all", "def_r ind ( ( 0 + 0 = 0 ) ∧ ∀ x ( ( 0 + x = x ) ⇒ ( 0 + S x = S x ) ) ) ⇒ ∀ x ( 0 + x = x )", "ua ind PA_ind", "def_r goal ∀ x ( 0 + x = x )", "ir goal PC2 base all_step ind"}, {}},
        {{"def_r z0 0 = 0", "ua z0 E1", "def_r q1_bz ( ∀ x ( x ⋅ 0 = 0 ) ) ⇒ ( 0 ⋅ 0 = 0 )", "ua q1_bz Q1", "def_r base 0 ⋅ 0 = 0", "ir base PC2 mul_zero q1_bz", "def_r q1_s1 ( ∀ x ∀ y ( x ⋅ S y = ( x ⋅ y ) + x ) ) ⇒ ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )", "ua q1_s1 Q1", "def_r s1 ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )", "ir s1 PC2 mul_succ q1_s1", "intro s1 x sx", "def_r q1_c1 ( ∀ x ∀ y ( x = y ⇒ ( x + 0 ) = ( y + 0 ) ) ) ⇒ ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )", "ua q1_c1 Q1", "def_r c1 ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )", "ir c1 PC2 add_cong q1_c1", "def_r q1_c2 ( ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) ) ) ⇒ ( ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) )", "ua q1_c2 Q1", "def_r c2 ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 )", "ir c2 PC2 c1 q1_c2", "def_r q1_az ( ∀ x ( x + 0 = x ) ) ⇒ ( 0 + 0 = 0 )", "ua q1_az Q1", "def_r az 0 + 0 = 0", "ir az PC2 add_zero q1_az", "def_r q1_t1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )", "ua q1_t1 Q1", "def_r t1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )", "ir t1 PC2 trans_eq q1_t1", "def_r q1_t2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )", "ua q1_t2 Q1", "def_r t2 ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )", "ir t2 PC2 t1 q1_t2", "def_r q1_t3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 ) )", "ua q1_t3 Q1", "def_r t3 ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 )", "ir t3 PC2 t2 q1_t3", "def_r q1_u1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )", "ua q1_u1 Q1", "def_r u1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )", "ir u1 PC2 trans_eq q1_u1", "def_r q1_u2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )", "ua q1_u2 Q1", "def_r u2 ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )", "ir u2 PC2 u1 q1_u2", "def_r q1_u3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0 )", "ua q1_u3 Q1", "def_r u3 ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0", "ir u3 PC2 u2 q1_u3", "def_r step ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 )", "ir step PC2 sx c2 az t3 u3", "def_r qr_in 0 = 0 ⇒ ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )", "ir qr_in PC2 step", "def_r qr_all 0 = 0 ⇒ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )", "ir qr_all QR1 qr_in", "def_r all_step ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )", "ir all_step PC2 z0 qr_all", "def_r ind ( ( 0 ⋅ 0 = 0 ) ∧ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) ) ) ⇒ ∀ x ( 0 ⋅ x = 0 )", "ua ind PA_ind", "def_r goal ∀ x ( 0 ⋅ x = 0 )", "ir goal PC2 base all_step ind"}, {}},
        {{"def_r le \"pt1 ≤ pt2\" ∃ pv1 ( pt1 + pv1 = pt2 )", "def_r goal ∀ x ( 0 ≤ x )", "mission goal", "intro y gy", "fold le", "intro zero_add y zy", "def_r q2 ( 0 + y = y ) ⇒ ∃ w ( 0 + w = y )", "ua q2 Q2", "apply PC2 zy q2"}, {"w"}},
    };

    verify_all_levels_in_game("basics_of_itp", basics);
    verify_all_levels_in_game("advanced_repl_commands", adv);
    verify_all_levels_in_game("natural_number_game", nng);
    verify_all_levels_in_game("set_theory", set_th);

    std::cout << "ALL_PORTED_GAME_TESTS_PASSED (64 levels verified)\n";
    return 0;
}
