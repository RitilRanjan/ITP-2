#include "../src/Commands.h"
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

struct MockIoPrompt: public io_prompt_handler{
    vs filenames;
    vector<bool> confirms;
    size_t f_idx = 0;
    size_t c_idx = 0;
    size_t fname_calls = 0;

    string request_filename(const string&) override{
        ++fname_calls;
        assert(f_idx < filenames.size());
        return filenames[f_idx++];
    }
    bool request_confirmation(const string&) override{
        assert(c_idx < confirms.size());
        return confirms[c_idx++];
    }
};

struct MockExpandPromptP: public expand_prompt_handler{
    vs inputs;
    size_t idx = 0;
    string request_placeholder_input(size_t) override{
        assert(idx < inputs.size());
        return inputs[idx++];
    }
    bool confirm_variable_capture(const string&) override{ return true; }
};

static size_t sid_of(const string& s){
    assert(symbol_map.count(s));
    return symbol_map.at(s);
}

static void assert_throws(command_context& ctx, const string& cmd){
    bool threw = false;
    try{ execute_command(ctx, cmd); }catch(const std::exception&){ threw = true; }
    assert(threw);
}

static command_context make_test_ctx(std::ostringstream& out, io_prompt_handler* io = nullptr,
                                     expand_prompt_handler* ep = nullptr){
    command_context ctx;
    init_root_env(ctx.env_stack);
    ctx.out = &out;
    ctx.io_handler = io;
    ctx.prompt_handler = ep;
    ctx.use_color = false;
    ctx.state_dir = "build/test_persist_states";
    ctx.history_dir = "build/test_persist_hist";
    ctx.perm_bin.swap_file_path = "build/test_persist_states/.test_swap.bin";
    return ctx;
}

static void test_is_and_apply(){
    reset_all();
    std::ostringstream out;
    auto ctx = make_test_ctx(out);

    // apply rejected in root env
    assert(execute_command(ctx, "cv x y z"));
    assert(execute_command(ctx, "def_r eq_xx x = x"));
    assert_throws(ctx, "apply E1");

    // apply E1 and PC2 inside missions
    assert(execute_command(ctx, "def_r goal x = y ⇒ y = x"));
    assert(execute_command(ctx, "mission goal"));
    assert(execute_command(ctx, "imply h_eq g_yx"));
    assert(execute_command(ctx, "def_r e3 x = y ⇒ ( x = x ⇒ y = x )"));
    assert(execute_command(ctx, "ua e3 E3"));
    assert(execute_command(ctx, "ua eq_xx E1"));
    assert(execute_command(ctx, "apply PC2 h_eq eq_xx e3"));
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sid_of("goal")));

    // apply E1 directly on mission target
    assert(execute_command(ctx, "def_r refl_y y = y"));
    assert(execute_command(ctx, "mission refl_y"));
    assert(execute_command(ctx, "apply E1"));
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sid_of("refl_y")));

    // 0-ary schema instantiation (`is`): P_sch -> eq_xx, with and without variable capture
    assert(execute_command(ctx, "def_r P_sch"));
    assert(execute_command(ctx, "def_r taut_sch P_sch ⇒ P_sch"));
    assert(execute_command(ctx, "ir taut_sch PC2"));
    assert(is_proven_anywhere(ctx.env_stack, sid_of("taut_sch")));

    assert(execute_command(ctx, "is taut_sch 1 P_sch eq_xx taut_part"));
    assert(is_proven_anywhere(ctx.env_stack, sid_of("taut_part")));
    assert(ast_to_string(ast_table.at(sid_of("taut_part")).get()) == "eq_xx ⇒ P_sch");

    assert(execute_command(ctx, "is taut_sch P_sch eq_xx taut_inst"));
    assert(is_proven_anywhere(ctx.env_stack, sid_of("taut_inst")));
    assert(ast_to_string(ast_table.at(sid_of("taut_inst")).get()) == "eq_xx ⇒ eq_xx");

    // Variable capture check on `is`: substituting formula containing free `x` inside `∀ x (...)`
    assert(execute_command(ctx, "def_r cap_sch ( ∀ x ( P_sch ) ) ⇒ ( ∀ x ( P_sch ) )"));
    assert(execute_command(ctx, "ir cap_sch PC2"));
    assert(execute_command(ctx, "is cap_sch P_sch eq_xx cap_inst"));
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("cap_inst")));

    // Parameterized relation/function schemas & incompatible signature rejection
    assert(execute_command(ctx, "cpt t1 t2"));
    assert(execute_command(ctx, "cpu u1"));
    assert(execute_command(ctx, "def_r rel_sch \"t1 # t2\""));
    assert(execute_command(ctx, "def_r rel_lt \"t1 < t2\" t1 = t2"));
    assert(execute_command(ctx, "def_r rel_bad \"t1 $ u1\" t1 = u1"));
    assert(execute_command(ctx, "def_r use_rel ( x # y ) ∧ ( y # z )"));
    assert(execute_command(ctx, "is use_rel rel_sch rel_lt use_lt"));
    assert(ast_to_string(ast_table.at(sid_of("use_lt")).get()) == "( x < y ) ∧ ( y < z )");
    assert_throws(ctx, "is use_rel rel_sch rel_bad bad_is");// pt vs pu mismatch

    std::cout << "[PASS] test_is_and_apply\n";
}

static void test_print_state_and_recursive_priority(){
    reset_all();
    std::ostringstream out;
    auto ctx = make_test_ctx(out);
    ctx.use_color = true;

    assert(execute_command(ctx, "cv x y"));
    assert(execute_command(ctx, "cpt t1"));
    assert(execute_command(ctx, "def_f c_sch"));
    assert(execute_command(ctx, "def_r eqx x = x"));
    assert(execute_command(ctx, "ua eqx E1"));

    // Colored 2D tree print
    out.str("");
    assert(execute_command(ctx, "print eqx"));
    assert(out.str().find("\033[") != string::npos);
    assert(out.str().find("x") != string::npos);

    // State command inside child mission: checks red header, orange headings, black nicknames, omitted empty categories
    assert(execute_command(ctx, "def_r goal y = y"));
    assert(execute_command(ctx, "mission goal"));
    assert(execute_command(ctx, "cv local_v"));
    out.str("");
    assert(execute_command(ctx, "state"));
    string st_s = out.str();
    assert(st_s.find("\033[31mEnvironment 0") != string::npos);
    assert(st_s.find("\033[31mEnvironment 1") != string::npos);
    assert(st_s.find("\033[38;5;208mConstants") == string::npos);// no constants created -> omitted!
    assert(st_s.find("\033[38;5;208mNatural Variables") != string::npos);
    assert(st_s.find("\033[30mlocal_v\033[0m") != string::npos);
    assert(execute_command(ctx, "exit"));

    // Recursive priority clash chain + swap + rollback
    ctx.use_color = false;
    vector<float> clash_ans = {1.0f};
    size_t ci = 0;
    ctx.priority_prompter = [&](const string&, float){ return clash_ans[ci++]; };
    assert(execute_command(ctx, "def_f abs \"| t1 |\" t1"));
    assert(execute_command(ctx, "def_f norm \"| t1 |\" t1"));// clashing 0.0 -> prompted 1.0f
    clash_ans = {2.0f}; ci = 0;
    assert(execute_command(ctx, "def_f card \"| t1 |\" t1"));// 0.0 -> prompt 2.0f
    // Now abs=0.0, norm=1.0, card=2.0. Set priority abs 1.0 -> clashes norm(1.0)->2.0 -> clashes card(2.0)->3.0!
    vector<float> chain_ans = {2.0f, 3.0f};
    size_t chi = 0;
    ctx.priority_prompter = [&](const string&, float){
        assert(chi < chain_ans.size());
        return chain_ans[chi++];
    };
    assert(execute_command(ctx, "priority abs 1.0"));
    assert(chi == 2);
    assert(rule_table[symbol_to_rule.at(sid_of("abs"))]->first.priority == 1.0f);
    assert(rule_table[symbol_to_rule.at(sid_of("norm"))]->first.priority == 2.0f);
    assert(rule_table[symbol_to_rule.at(sid_of("card"))]->first.priority == 3.0f);

    // Direct swap via clash recursion: priority abs 2.0 clashes with norm(2.0), user puts norm at 1.0!
    chain_ans = {1.0f}; chi = 0;
    assert(execute_command(ctx, "priority abs 2.0"));
    assert(rule_table[symbol_to_rule.at(sid_of("abs"))]->first.priority == 2.0f);
    assert(rule_table[symbol_to_rule.at(sid_of("norm"))]->first.priority == 1.0f);

    // Indirect bump of predefined rule (F -> T = T at 0.0)
    assert(execute_command(ctx, "cpt t2"));
    chain_ans = {4.0f}; chi = 0;
    assert(execute_command(ctx, "def_r dup_eq \"t1 = t2\" t1 = t2"));// clashes predefined F -> T = T at 0.0 -> dup_eq gets 4.0
    assert(rule_table[symbol_to_rule.at(sid_of("dup_eq"))]->first.priority == 4.0f);
    chain_ans = {-1.0f}; chi = 0;// bumping dup_eq to 0.0 clashes predefined F -> T = T -> moves predefined to -1.0!
    assert(execute_command(ctx, "priority dup_eq 0.0"));
    assert(rule_table[symbol_to_rule.at(sid_of("dup_eq"))]->first.priority == 0.0f);

    std::cout << "[PASS] test_print_state_and_recursive_priority\n";
}

static void test_undo_redo_and_recycle_bins(){
    reset_all();
    std::ostringstream out;
    MockExpandPromptP ep;
    auto ctx = make_test_ctx(out, nullptr, &ep);

    // Bounds safety
    assert_throws(ctx, "undo");
    assert_throws(ctx, "redo");

    // Creation + undo (TempRecycleBin) + redo
    assert(execute_command(ctx, "cv x y"));
    size_t after_cv_sym = symbol_table.size();
    assert(execute_command(ctx, "def_r eqx x = x"));
    assert(execute_command(ctx, "ua eqx E1"));
    assert(is_proven_anywhere(ctx.env_stack, sid_of("eqx")));

    assert(execute_command(ctx, "undo"));// undoes ua eqx E1
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("eqx")));
    assert(execute_command(ctx, "undo"));// undoes def_r eqx
    assert(!symbol_map.count("eqx"));
    assert(ctx.temp_bin.stack.size() == 1);

    // Read-only meta commands (state / help) do NOT clear TempRecycleBin
    assert(execute_command(ctx, "state"));
    assert(execute_command(ctx, "help"));
    assert(ctx.temp_bin.stack.size() == 1);

    assert(execute_command(ctx, "redo"));// restores eqx
    assert(symbol_map.count("eqx"));
    assert(execute_command(ctx, "redo"));// re-proves eqx
    assert(is_proven_anywhere(ctx.env_stack, sid_of("eqx")));
    assert(ctx.temp_bin.stack.empty());

    // New mutating command after undo clears TempRecycleBin & truncates redo tail
    assert(execute_command(ctx, "undo"));
    assert(execute_command(ctx, "undo"));
    assert(!ctx.temp_bin.stack.empty());
    assert(execute_command(ctx, "def_r eqy y = y"));
    assert(ctx.temp_bin.stack.empty());
    assert(symbol_table.size() > after_cv_sym);
    assert_throws(ctx, "redo");

    // In-place neg+ & df undo/redo
    assert(execute_command(ctx, "def_r m_f x = y"));
    assert(execute_command(ctx, "neg+ m_f"));
    assert(ast_to_string(ast_table.at(sid_of("m_f")).get()) == "¬¬(x = y)");
    assert(ctx.perm_bin.ram_stack.size() == 1);// old AST stored in PermanentRecycleBin
    assert(execute_command(ctx, "undo"));
    assert(ast_to_string(ast_table.at(sid_of("m_f")).get()) == "x = y");
    assert(ctx.perm_bin.ram_stack.empty());
    assert(ctx.temp_bin.stack.size() == 1);
    assert(execute_command(ctx, "redo"));
    assert(ast_to_string(ast_table.at(sid_of("m_f")).get()) == "¬¬(x = y)");
    assert(ctx.perm_bin.ram_stack.size() == 1);

    assert(execute_command(ctx, "ua eqy E1"));
    assert(execute_command(ctx, "df eqy"));
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("eqy")));
    assert(execute_command(ctx, "undo"));
    assert(is_proven_anywhere(ctx.env_stack, sid_of("eqy")));
    assert(execute_command(ctx, "redo"));
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("eqy")));

    // Cascade pop mission + contra: undo restores popped env & symbols; redo re-closes onto PermBin
    assert(execute_command(ctx, "def_r g_sym x = y ⇒ y = x"));
    assert(execute_command(ctx, "mission g_sym"));
    assert(execute_command(ctx, "imply h_eq g_yx"));
    assert(execute_command(ctx, "def_r e1x x = x"));
    assert(execute_command(ctx, "ua e1x E1"));
    assert(execute_command(ctx, "def_r e3 x = y ⇒ ( x = x ⇒ y = x )"));
    assert(execute_command(ctx, "ua e3 E3"));
    assert(execute_command(ctx, "ir g_yx PC2 h_eq e1x e3"));// closes mission!
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sid_of("g_sym")));

    assert(execute_command(ctx, "undo"));// re-enters mission g_sym with g_yx unproven!
    assert(ctx.env_stack.size() == 2);
    assert(symbol_map.count("h_eq") && symbol_map.count("e3"));
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("g_sym")));
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("g_yx")));

    assert(execute_command(ctx, "redo"));// closes mission g_sym again!
    assert(ctx.env_stack.size() == 1);
    assert(is_proven_anywhere(ctx.env_stack, sid_of("g_sym")));
    assert(!symbol_map.count("h_eq"));

    // Undo and redo rule priority swap cleanly
    ctx.priority_prompter = [](const string&, float){ return 0.0f; };
    assert(execute_command(ctx, "cpt t1"));
    ctx.priority_prompter = [](const string&, float){ return 1.0f; };
    assert(execute_command(ctx, "def_f f_a \"| t1 |\" t1"));
    ctx.priority_prompter = [](const string&, float){ return 2.0f; };
    assert(execute_command(ctx, "def_f f_b \"| t1 |\" t1"));// 0.0 clashes f_a -> sets 2.0
    ctx.priority_prompter = [](const string&, float){ return 0.0f; };
    assert(execute_command(ctx, "priority f_a 2.0"));// swap f_a(0->2) and f_b(2->0)
    assert(rule_table[symbol_to_rule.at(sid_of("f_a"))]->first.priority == 2.0f);
    assert(rule_table[symbol_to_rule.at(sid_of("f_b"))]->first.priority == 0.0f);
    assert(execute_command(ctx, "undo"));
    assert(rule_table[symbol_to_rule.at(sid_of("f_a"))]->first.priority == 0.0f);
    assert(rule_table[symbol_to_rule.at(sid_of("f_b"))]->first.priority == 2.0f);
    assert(execute_command(ctx, "redo"));
    assert(rule_table[symbol_to_rule.at(sid_of("f_a"))]->first.priority == 2.0f);
    assert(rule_table[symbol_to_rule.at(sid_of("f_b"))]->first.priority == 0.0f);

    // Target-mode in-place fold (after imply creates local target) introducing extra variable via prompt -> undo / redo!
    assert(execute_command(ctx, "cpv pv_x"));
    assert(execute_command(ctx, "def_r sub \"t1 ⊆ t1\" ∀ pv_x ( pv_x ∈ t1 ⇒ pv_x ∈ t1 )"));
    assert(execute_command(ctx, "def_r m_sub y = y ⇒ x ⊆ x"));
    assert(execute_command(ctx, "mission m_sub"));
    assert(execute_command(ctx, "imply h_yy tgt_sub"));
    ep.inputs.push_back("w_new");
    assert(execute_command(ctx, "fold sub 1"));
    assert(symbol_map.count("w_new"));
    assert(ast_to_string(ast_table.at(sid_of("tgt_sub")).get()).find("w_new") != string::npos);
    assert(execute_command(ctx, "undo"));
    assert(!symbol_map.count("w_new"));
    assert(ast_to_string(ast_table.at(sid_of("tgt_sub")).get()) == "x ⊆ x");
    assert(execute_command(ctx, "redo"));
    assert(symbol_map.count("w_new"));
    assert(ast_to_string(ast_table.at(sid_of("tgt_sub")).get()).find("w_new") != string::npos);

    std::cout << "[PASS] test_undo_redo_and_recycle_bins\n";
}

static void test_swap_restore_and_save_load_persistence(){
    fs::remove_all("build/test_persist_states");
    fs::remove_all("build/test_persist_hist");

    reset_all();
    std::ostringstream out;
    MockIoPrompt io;
    auto ctx = make_test_ctx(out, &io, nullptr);

    // Populate 3 destroyed env records in PermanentRecycleBin via mission + exit
    assert(execute_command(ctx, "cv x y z"));
    assert(execute_command(ctx, "def_r g1 x = x"));
    assert(execute_command(ctx, "def_r g2 y = y"));
    assert(execute_command(ctx, "def_r g3 z = z"));

    assert(execute_command(ctx, "mission g1"));
    assert(execute_command(ctx, "cv m1v"));
    assert(execute_command(ctx, "exit"));// perm_bin[0]

    assert(execute_command(ctx, "mission g2"));
    assert(execute_command(ctx, "cv m2v"));
    assert(execute_command(ctx, "exit"));// perm_bin[1]

    assert(execute_command(ctx, "mission g3"));
    assert(execute_command(ctx, "cv m3v"));
    assert(execute_command(ctx, "exit"));// perm_bin[2] (top)
    assert(ctx.perm_bin.ram_stack.size() == 3);

    // Swap bottom 2 records to disk!
    assert(execute_command(ctx, "swap 2"));
    assert(ctx.perm_bin.ram_stack.size() == 1);
    assert(ctx.perm_bin.swapped_out_count == 2);

    // Undoing 3rd exit (in RAM) works; undoing 2nd exit (swapped!) throws cleanly!
    assert(execute_command(ctx, "undo"));// exit g3
    assert(ctx.env_stack.size() == 2);
    assert(symbol_map.count("m3v"));
    assert(execute_command(ctx, "undo"));// cv m3v
    assert(execute_command(ctx, "undo"));// mission g3
    assert(ctx.env_stack.size() == 1);
    assert_throws(ctx, "undo");// exit g2 is swapped out!
    assert(ctx.env_stack.size() == 1);// state untouched after throw!
    assert(execute_command(ctx, "redo"));// mission g3
    assert(execute_command(ctx, "redo"));// cv m3v
    assert(execute_command(ctx, "redo"));// exit g3 -> back on perm_bin
    assert(ctx.perm_bin.ram_stack.size() == 1);

    // Save snapshot WITH swapped_out_count == 2 and swap link!
    io.confirms = {false, true};
    io.filenames = {"snap1"};
    assert(execute_command(ctx, "save"));// rejected
    assert(!saved_file_exists(ctx.state_dir, "snap1", ".zfcstate"));

    io.filenames = {"snap1"};
    assert(execute_command(ctx, "save"));
    assert(saved_file_exists(ctx.state_dir, "snap1", ".zfcstate"));

    // Test collision prompt in save: trying "snap1" calls show and re-prompts "snap2"
    io.confirms.push_back(true);
    io.filenames.push_back("snap1");
    io.filenames.push_back("snap2");
    out.str("");
    assert(execute_command(ctx, "save"));
    assert(out.str().find("already exists") != string::npos);
    assert(out.str().find("snap1") != string::npos);
    assert(saved_file_exists(ctx.state_dir, "snap2", ".zfcstate"));

    // Also create a long formula with custom priority before saving "snap_full"
    assert(execute_command(ctx, "def_r long_f \"reflexive x\" x = x"));
    assert(execute_command(ctx, "priority long_f 3.25"));
    assert(execute_command(ctx, "ua long_f E1"));
    io.confirms.push_back(true);
    io.filenames.push_back("snap_full");
    assert(execute_command(ctx, "save"));

    // Wipe everything and load snap_full!
    reset_all();
    ctx = make_test_ctx(out, &io, nullptr);
    io.filenames.push_back("snap_full");
    io.confirms.push_back(true);
    assert(execute_command(ctx, "load"));
    assert(symbol_map.count("long_f"));
    assert(long_names.count(sid_of("long_f")));
    assert(is_proven_anywhere(ctx.env_stack, sid_of("long_f")));
    assert(rule_table[symbol_to_rule.at(sid_of("long_f"))]->first.priority == 3.25f);
    assert(ctx.perm_bin.swapped_out_count == 2);

    // Restore bottom 2 swapped records & verify deep undo all the way back to g2 and g1!
    assert(execute_command(ctx, "restore 1"));
    assert(ctx.perm_bin.swapped_out_count == 1);
    assert(ctx.perm_bin.ram_stack.size() == 3);
    assert(execute_command(ctx, "restore 1"));
    assert(ctx.perm_bin.swapped_out_count == 0);
    assert(ctx.perm_bin.ram_stack.size() == 4);

    // Undo long_f ua, long_f priority, long_f def, g3 exit -> check inside g3!
    assert(execute_command(ctx, "undo"));// ua long_f E1
    assert(!is_proven_anywhere(ctx.env_stack, sid_of("long_f")));
    assert(execute_command(ctx, "undo"));// priority 3.25 -> 0
    assert(rule_table[symbol_to_rule.at(sid_of("long_f"))]->first.priority == 0.0f);
    assert(execute_command(ctx, "undo"));// def_r long_f
    assert(!symbol_map.count("long_f"));
    assert(execute_command(ctx, "undo"));// exit g3 -> restores m3v!
    assert(symbol_map.count("m3v"));
    assert(execute_command(ctx, "undo"));// cv m3v
    assert(execute_command(ctx, "undo"));// mission g3
    assert(execute_command(ctx, "undo"));// exit g2 -> restores m2v!
    assert(symbol_map.count("m2v"));
    assert(execute_command(ctx, "undo"));// cv m2v
    assert(execute_command(ctx, "undo"));// mission g2
    assert(execute_command(ctx, "undo"));// exit g1 -> restores m1v!
    assert(symbol_map.count("m1v"));

    // Test save_h / show_h / load_h!
    reset_all();
    out.str("");
    MockIoPrompt hio;
    auto hctx = make_test_ctx(out, &hio, nullptr);
    assert(execute_command(hctx, "cv a b"));
    assert(execute_command(hctx, "def_r ra a = a"));
    assert(execute_command(hctx, "ua ra E1"));
    assert(execute_command(hctx, "undo"));// must NOT pollute save_history!
    assert(execute_command(hctx, "redo"));
    assert(hctx.save_history.size() == 3);

    hio.confirms = {true, true};
    hio.filenames = {"h1", "h1", "h2"};
    assert(execute_command(hctx, "save_h"));
    assert(fs::exists("build/test_persist_hist/h1.zfch"));
    assert(fs::exists("build/test_persist_hist/h1.md"));
    {
        std::ifstream hmd("build/test_persist_hist/h1.md");
        std::ostringstream hms;
        hms << hmd.rdbuf();
        assert(hms.str().find("# Command History: h1") != string::npos);
        assert(hms.str().find("$a = a$") != string::npos);
    }
    out.str("");
    assert(execute_command(hctx, "save_h"));// collision on "h1" prints show_h and prompts "h2"
    assert(out.str().find("already exists") != string::npos);
    assert(fs::exists("build/test_persist_hist/h2.md"));
    out.str("");
    assert(execute_command(hctx, "show_h"));
    assert(out.str().find("h1") != string::npos);
    assert(out.str().find("h2") != string::npos);

    // Start fresh session, run pre-command, then load_h h1 -> resets save_history before replaying h1!
    reset_all();
    out.str("");
    MockIoPrompt lio;
    auto lctx = make_test_ctx(out, &lio, nullptr);
    assert(execute_command(lctx, "cv temp_before"));
    lio.filenames = {"h1"};
    lio.confirms = {true};
    assert(execute_command(lctx, "load_h"));
    assert(is_proven_anywhere(lctx.env_stack, sid_of("ra")));
    assert(lctx.save_history.size() == 3);// only the 3 commands from h1 (temp_before reset on load_h!)

    fs::remove_all("build/test_persist_states");
    fs::remove_all("build/test_persist_hist");
    std::cout << "[PASS] test_swap_restore_and_save_load_persistence\n";
}

static void test_v3_tombstones_and_deleted_object_persistence(){
    reset_all();
    namespace fs = std::filesystem;
    fs::remove_all("build/test_persist_v3");
    std::ostringstream out;
    MockIoPrompt io;
    auto ctx = make_test_ctx(out, &io, nullptr);
    ctx.state_dir = "build/test_persist_v3";

    assert(execute_command(ctx, "cv a b"));
    assert(execute_command(ctx, "def_r eq_a a = a"));
    assert(execute_command(ctx, "ua eq_a E1"));
    assert(execute_command(ctx, "do eq_a"));
    assert(!symbol_map.count("eq_a"));

    io.confirms = {true};
    io.filenames = {"v3_snap"};
    assert(execute_command(ctx, "save"));
    assert(fs::exists("build/test_persist_v3/v3_snap.zfcstate"));
    assert(fs::exists("build/test_persist_v3/v3_snap.md"));
    {
        std::ifstream md("build/test_persist_v3/v3_snap.md");
        std::ostringstream ms;
        ms << md.rdbuf();
        string md_str = ms.str();
        size_t hist_pos = md_str.find("## Saved Command History");
        string env_section = (hist_pos == string::npos) ? md_str : md_str.substr(0, hist_pos);
        assert(env_section.find("`eq_a`") == string::npos);
    }

    reset_all();
    MockIoPrompt io2;
    auto ctx2 = make_test_ctx(out, &io2, nullptr);
    ctx2.state_dir = "build/test_persist_v3";
    io2.filenames = {"v3_snap"};
    io2.confirms = {true};
    assert(execute_command(ctx2, "load"));
    assert(!symbol_map.count("eq_a"));
    assert(symbol_map.count("a"));

    // Undo after loading v3 state restores eq_a and its proven status!
    assert(execute_command(ctx2, "undo"));
    assert(symbol_map.count("eq_a"));
    assert(is_proven_anywhere(ctx2.env_stack, sid_of("eq_a")));

    fs::remove_all("build/test_persist_v3");
    std::cout << "[PASS] test_v3_tombstones_and_deleted_object_persistence\n";
}

int main(){
    test_is_and_apply();
    test_print_state_and_recursive_priority();
    test_undo_redo_and_recycle_bins();
    test_swap_restore_and_save_load_persistence();
    test_v3_tombstones_and_deleted_object_persistence();
    std::cout << "ALL_PERSISTENCE_TESTS_PASSED\n";
    return 0;
}
