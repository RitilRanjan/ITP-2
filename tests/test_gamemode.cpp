#include "../src/GameMode.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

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

struct MockGmIo: public io_prompt_handler{
    vs filenames;
    vector<bool> confirms;
    size_t fi = 0, ci = 0;
    string request_filename(const string&) override{ return filenames[fi++]; }
    bool request_confirmation(const string&) override{ return confirms[ci++]; }
};

static void assert_throws(command_context& ctx, const string& cmd){
    bool threw = false;
    try{ execute_command(ctx, cmd); }catch(const std::exception&){ threw = true; }
    assert(threw);
}

static void test_markdown_state_sidecar(){
    fs::remove_all("build/test_gm_states");
    reset_all();
    std::ostringstream out;
    MockGmIo io;
    io.confirms = {true};
    io.filenames = {"md_snap"};

    command_context ctx;
    init_root_env(ctx.env_stack);
    ctx.out = &out;
    ctx.io_handler = &io;
    ctx.state_dir = "build/test_gm_states";
    ctx.perm_bin.swap_file_path = "build/test_gm_states/.swap.bin";

    assert(execute_command(ctx, "cv x"));
    assert(execute_command(ctx, "def_r refl x = x"));
    assert(execute_command(ctx, "ua refl E1"));
    assert(execute_command(ctx, "save"));

    assert(fs::exists("build/test_gm_states/md_snap.zfcstate"));
    assert(fs::exists("build/test_gm_states/md_snap.md"));

    std::ifstream ifs("build/test_gm_states/md_snap.md");
    std::ostringstream md_content;
    md_content << ifs.rdbuf();
    string md = md_content.str();
    assert(md.find("# Program State: md_snap") != string::npos);
    assert(md.find("`refl` := $x = x$") != string::npos);
    assert(md.find("Proven Formulas: `refl`") != string::npos);

    fs::remove_all("build/test_gm_states");
    std::cout << "[PASS] test_markdown_state_sidecar\n";
}

static void create_test_gm_games(){
    fs::remove_all("build/test_gm_games");
    fs::create_directories("build/test_gm_games/equality_world");
    fs::create_directories("build/test_gm_games/logic_world");

    auto write_file_str = [](const fs::path& p, const string& s){
        std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
        ofs << s;
    };

    write_file_str("build/test_gm_games/equality_world/level_1.md",
        "# Level 1: Reflexivity\n\n## Theory: FOL\n\n## Initial State\n- `cv x`\n\n"
        "## Goal Formulas\n- x = x\n\n## Locked Commands\n- auto\n\n## Hints\n1. Use 'ua refl E1'.\n");

    write_file_str("build/test_gm_games/equality_world/level_2.md",
        "# Level 2: Symmetry\n\n## Theory: FOL\n\n## Initial State\n- `cv x y`\n- `def_r sym x = y ⇒ y = x`\n\n"
        "## Goal Formulas\n- x = y ⇒ y = x\n\n## Locked Commands\n- auto, simp_l, simp_r\n\n"
        "## Hints\n1. Enter 'mission sym'.\n2. Use 'imply h_xy goal_yx'.\n3. Finish with 'apply PC2 h_xy eqx e3'.\n");

    write_file_str("build/test_gm_games/logic_world/level_1.md",
        "# Level 1: Double Negation\n\n## Theory: FOL\n\n## Initial State\n- `def_r Phi`\n\n"
        "## Goal Formulas\n- ( ¬ ¬ Phi ) ⇒ Phi\n\n## Locked Commands\n- auto\n\n"
        "## Hints\n1. Use 'neg- h_nnp p_ded'.\n2. Finish with 'apply PC2 p_ded'.\n");

    write_file_str("build/test_gm_games/logic_world/level_2.md",
        "# Level 2: Epsilon & Universal\n\n## Theory: FOL\n\n"
        "## Initial State\n- `cv x y`\n- `def_r xx y = y`\n- `ua xx E1`\n"
        "- `def_r q2 ( y = y ) ⇒ ∃ x ( x = y )`\n- `ua q2 Q2`\n"
        "- `def_r ex_eq ∃ x ( x = y )`\n- `ir ex_eq PC2 xx q2`\n\n"
        "## Goal Terms\n- t_eps := ε x ( x = y )\n\n"
        "## Goal Formulas\n- ∀ x ( x = x )\n\n"
        "## Locked Commands\n- auto\n\n## Hints\n1. Prove both.\n");
}

static void test_level_parsing_locks_disabled_and_hints(){
    vs real_games = list_games("games");
    assert(real_games.size() >= 4);
    assert(real_games[0] == "basics_of_itp");
    assert(real_games[1] == "advanced_repl_commands");
    assert(real_games[2] == "natural_number_game");
    assert(real_games[3] == "set_theory");

    create_test_gm_games();
    vs games = list_games("build/test_gm_games");
    assert(games.size() >= 2);
    assert(std::find(games.begin(), games.end(), "equality_world") != games.end());
    assert(std::find(games.begin(), games.end(), "logic_world") != games.end());

    vector<GameLevel> eq_lvls = load_game_levels("build/test_gm_games", "equality_world");
    assert(eq_lvls.size() == 2);

    std::ostringstream out;
    command_context ctx;
    ctx.out = &out;
    ctx.use_color = false;
    setup_game_level(ctx, eq_lvls[1], true);

    string intro = out.str();
    assert(intro.find("Goal Formula(s) to create & prove:") != string::npos);
    assert(intro.find("Initial Program State:") != string::npos);
    assert(intro.find("Enter 'mission sym'.") != string::npos);
    assert(intro.find("Hint 1/") == string::npos);
    assert(intro.find("Theory:") == string::npos);
    assert(intro.find("Locked Commands") == string::npos);
    assert(intro.find("Locked Axioms") == string::npos);
    assert(intro.find("Locked Rules") == string::npos);
    assert(ctx.undo_history.empty());
    assert(ctx.history_cursor == 0);
    assert_throws(ctx, "undo");// cannot undo author setup!

    // Disabled commands in game mode
    for(const string& dis:{"save", "load", "save_h", "load_h", "show", "show_h", "swap 1", "restore 1"}){
        assert_throws(ctx, dis);
    }

    // Per-level locked commands
    assert_throws(ctx, "auto sym");
    assert_throws(ctx, "simp_l sym x y");
    assert_throws(ctx, "simp_r sym x y");

    // hint command advances hints cleanly without polluting undo_history
    out.str("");
    assert(execute_command(ctx, "hint"));
    assert(out.str().find("Use 'imply h_xy goal_yx'.") != string::npos);
    assert(out.str().find("Hint 2/") == string::npos);
    out.str("");
    assert(execute_command(ctx, "hint"));
    assert(out.str().find("Finish with 'apply PC2 h_xy eqx e3'.") != string::npos);
    out.str("");
    assert(execute_command(ctx, "hint"));
    assert(out.str().find("No more hints available") != string::npos);
    assert(ctx.undo_history.empty());

    // hint rejected in creative mode
    ctx.game.active = false;
    assert_throws(ctx, "hint");

    std::cout << "[PASS] test_level_parsing_locks_disabled_and_hints\n";
}

static void test_goal_terms_and_goal_formulas_clearing(){
    vector<GameLevel> lw_lvls = load_game_levels("build/test_gm_games", "logic_world");
    assert(lw_lvls.size() == 2);

    std::ostringstream out;
    command_context ctx;
    ctx.out = &out;
    ctx.use_color = false;
    setup_game_level(ctx, lw_lvls[1], false);

    assert(!is_level_cleared(lw_lvls[1], ctx));

    // Satisfy ONLY the goal formula (∀x (x = x)): still not cleared until goal term (ε x (x = y)) exists!
    assert(execute_command(ctx, "def_r all_xx ∀ x ( x = x )"));
    assert(execute_command(ctx, "mission all_xx"));
    assert(execute_command(ctx, "intro z eq_zz"));
    assert(execute_command(ctx, "ua eq_zz E1"));
    assert(!is_level_cleared(lw_lvls[1], ctx));

    // Also open a fake mission to verify unclosed assumptions never falsely clear.
    assert(execute_command(ctx, "epsilon ex_eq t_eps f_eps"));
    assert(is_level_cleared(lw_lvls[1], ctx));

    std::cout << "[PASS] test_goal_terms_and_goal_formulas_clearing\n";
}

static void test_end_to_end_run_app_menus(){
    // 1. Creative mode startup test (select FOL = 1, and also verify PA = 3)
    {
        std::istringstream in("creative\n1\ncv x\ndef_r r1 x = x\nua r1 E1\nexit\n");
        std::ostringstream out;
        run_app(in, out, "games");
        assert(out.str().find("Select formal theory:") != string::npos);
        assert(out.str().find("Creative Mode [FOL]") != string::npos);
        assert(out.str().find("Proved r1 by axiom E1.") != string::npos);
    }
    {
        std::istringstream in("creative\npa\ncv x\ndef_r p1 ¬ ( S x = 0 )\nua p1 PA1\nexit\n");
        std::ostringstream out;
        run_app(in, out, "games");
        assert(out.str().find("Creative Mode [PA]") != string::npos);
        assert(out.str().find("Proved p1 by axiom PA1.") != string::npos);
    }

    // 2. Game mode full navigation:
    //    Game menu (by name "equality_world") -> Level 1 -> blocked auto & save -> solve -> Option 1 (next level) ->
    //    Level 2 -> solve -> Option 2 (level menu) -> exit -> Game menu (by name "logic_world") -> Level 1 -> solve ->
    //    Option 2 (level menu) -> exit (game menu) -> exit (program terminates)
    {
        std::istringstream in(
            "2\n"
            "equality_world\n"
            "1\n"
            "auto r\n"
            "save\n"
            "def_r refl x = x\n"
            "ua refl E1\n"
            "1\n"
            "mission sym\n"
            "imply h_xy goal_yx\n"
            "def_r eqx x = x\n"
            "ua eqx E1\n"
            "def_r e3 x = y ⇒ ( x = x ⇒ y = x )\n"
            "ua e3 E3\n"
            "apply PC2 h_xy eqx e3\n"
            "2\n"
            "exit\n"
            "logic_world\n"
            "1\n"
            "def_r dneg ( ¬ ¬ Phi ) ⇒ Phi\n"
            "mission dneg\n"
            "imply h_nnp target_p\n"
            "neg- h_nnp p_ded\n"
            "apply PC2 p_ded\n"
            "2\n"
            "exit\n"
            "exit\n"
        );
        std::ostringstream out;
        run_app(in, out, "build/test_gm_games");
        string s = out.str();

        // Count all 3 "congratulations! level cleared" occurrences!
        size_t pos = 0, clears = 0;
        while((pos = s.find("congratulations! level cleared", pos)) != string::npos){
            ++clears;
            pos += 10;
        }
        assert(clears == 3);
        assert(s.find("Error: Command 'auto' is locked in this level") != string::npos);
        assert(s.find("Error: Command 'save' is disabled in game mode") != string::npos);
        assert(s.find("1. Reflexivity") != string::npos);
        assert(s.find("1. Level 1: Reflexivity") == string::npos);
        assert(s.find("Enter 'mission sym'.") != string::npos);
        assert(s.find("Use 'neg- h_nnp p_ded'.") != string::npos);
        assert(s.find("Hint 1/") == string::npos);
        assert(s.find("equality_world") != string::npos);
        assert(s.find("logic_world") != string::npos);
    }

    // 3. Early exit from a level returns to level menu, then exit to game menu, then exit program
    {
        std::istringstream in("game\n1\n1\nexit\nexit\nexit\n");
        std::ostringstream out;
        run_app(in, out, "build/test_gm_games");
        assert(out.str().find("Enter level number") != string::npos);
        assert(out.str().find("Enter game name or serial number") != string::npos);
    }
    fs::remove_all("build/test_gm_games");

    std::cout << "[PASS] test_end_to_end_run_app_menus\n";
}

static void test_zfcstate_unprovable_assumption_and_dependent_goal_nicknames(){
    reset_all();
    std::ostringstream sink;
    command_context init_ctx;
    init_root_env(init_ctx.env_stack);
    init_ctx.out = &sink;
    assert(execute_command(init_ctx, "cv x y"));
    assert(execute_command(init_ctx, "def_r ax_ex ∃ x ( x = y )"));
    // Directly inject unprovable assumption into root proven set (only possible via program state format!)
    init_ctx.env_stack[0].proven.insert(symbol_map.at("ax_ex"));
    string b64 = encode_base64(serialize_state_bytes(
        init_ctx.env_stack, init_ctx.undo_history, 0, {}, init_ctx.perm_bin, init_ctx.temp_bin));

    fs::create_directories("build/test_custom_game/g1");
    {
        std::ofstream ofs("build/test_custom_game/g1/level_1.md", std::ios::binary | std::ios::trunc);
        ofs << "# Level 1: Assumption & Dependent Goal\n\n"
            << "## Initial State\n```zfcstate\n" << b64 << "\n```\n\n"
            << "## Goal Terms\n- t_eps := ε x ( x = y )\n\n"
            << "## Goal Formulas\n- id_t := t_eps = t_eps\n\n"
            << "## Locked Commands\n- (none)\n\n"
            << "## Hints\n1. Use `epsilon ax_ex t_eps f_eps`, then `def_r id_t t_eps = t_eps` and `ua id_t E1`.\n";
    }

    vector<GameLevel> lvls = load_game_levels("build/test_custom_game", "g1");
    assert(lvls.size() == 1);
    command_context ctx;
    ctx.out = &sink;
    ctx.use_color = false;
    setup_game_level(ctx, lvls[0], false);
    assert(is_proven_anywhere(ctx.env_stack, symbol_map.at("ax_ex")));

    // Wrong nickname does not satisfy `t_eps` / `id_t`
    assert(execute_command(ctx, "epsilon ax_ex wrong_t wrong_f"));
    assert(!is_level_cleared(lvls[0], ctx));

    // Exact nicknames (`t_eps` and dependent `id_t := t_eps = t_eps`) clear the level!
    assert(execute_command(ctx, "epsilon ax_ex t_eps eq_eps"));
    assert(execute_command(ctx, "def_r id_t t_eps = t_eps"));
    assert(execute_command(ctx, "ua id_t E1"));
    assert(is_level_cleared(lvls[0], ctx));

    fs::remove_all("build/test_custom_game");
    std::cout << "[PASS] test_zfcstate_unprovable_assumption_and_dependent_goal_nicknames\n";
}

static void test_axiom_and_rule_locking(){
    fs::create_directories("build/test_locks_game/g1");
    {
        std::ofstream ofs("build/test_locks_game/g1/level_1.md", std::ios::binary | std::ios::trunc);
        ofs << "# Level 1: Axiom and Rule Locks\n\n"
            << "## Initial State\n- `cv x y`\n\n"
            << "## Goal Formulas\n- goal := ( x = x ) ⇒ ∀ y ( y = y )\n\n"
            << "## Allowed Commands\n- def_r, ua, ir, apply, apply2, mission, exit, search\n\n"
            << "## Allowed Axioms\n- E1\n\n"
            << "## Allowed Rules\n- QR1, PC2\n\n"
            << "## Hints\n1. Prove by `apply2 QR1`.\n";
    }
    vector<GameLevel> lvls = load_game_levels("build/test_locks_game", "g1");
    assert(lvls.size() == 1);
    assert(lvls[0].locked_axioms.count("E2") && !lvls[0].locked_axioms.count("E1"));
    assert(lvls[0].locked_rules.count("QR2") && lvls[0].locked_rules.count("PC1") && !lvls[0].locked_rules.count("QR1"));

    std::ostringstream out;
    command_context ctx;
    ctx.out = &out;
    ctx.use_color = false;
    setup_game_level(ctx, lvls[0], false);

    assert(execute_command(ctx, "def_r bad_e3 x = y ⇒ ( x = x ⇒ y = x )"));
    bool threw_e3 = false;
    try{ execute_command(ctx, "ua bad_e3 E3"); }catch(const std::exception&){ threw_e3 = true; }
    assert(threw_e3);

    bool threw_auto = false;
    try{ execute_command(ctx, "auto bad_e3"); }catch(const std::exception&){ threw_auto = true; }
    assert(threw_auto);

    assert(execute_command(ctx, "def_r goal ( x = x ) ⇒ ∀ y ( y = y )"));
    assert(execute_command(ctx, "mission goal"));
    bool threw_qr2 = false;
    try{ execute_command(ctx, "apply2 QR2 tmp_bad"); }catch(const std::exception&){ threw_qr2 = true; }
    assert(threw_qr2);

    assert(execute_command(ctx, "apply2 QR1 step"));
    assert(execute_command(ctx, "def_r yy y = y"));
    assert(execute_command(ctx, "ua yy E1"));
    assert(execute_command(ctx, "apply PC2 yy"));
    assert(is_level_cleared(lvls[0], ctx));

    fs::remove_all("build/test_locks_game");
    std::cout << "[PASS] test_axiom_and_rule_locking\n";
}

int main(){
    test_markdown_state_sidecar();
    test_level_parsing_locks_disabled_and_hints();
    test_goal_terms_and_goal_formulas_clearing();
    test_end_to_end_run_app_menus();
    test_zfcstate_unprovable_assumption_and_dependent_goal_nicknames();
    test_axiom_and_rule_locking();
    std::cout << "ALL_GAMEMODE_TESTS_PASSED\n";
    return 0;
}
