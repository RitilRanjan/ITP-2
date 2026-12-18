#pragma once
#include "Commands.h"

struct LevelGoalSpec{
    string raw_text;
    string required_nick;
    string required_sig;
    string expr_str;
    bool is_formula = true;
};

struct GameLevel{
    size_t level_num = 0;
    string title;
    FormalTheory theory = FormalTheory::ZFC;
    string init_state_b64;// base64-encoded ZFC1 program state snapshot
    vs init_commands;// optional legacy fallback
    vector<LevelGoalSpec> goal_terms;
    vector<LevelGoalSpec> goal_formulas;
    unordered_set<string> locked_commands;
    unordered_set<string> locked_axioms;
    unordered_set<string> locked_rules;
    vs hints;
    string file_path;
};

vector<string> list_games(const string& games_dir);
GameLevel parse_level_file(const string& file_path, size_t fallback_num = 1);
vector<GameLevel> load_game_levels(const string& games_dir, const string& game_name);

// Resets global kernel state cleanly, runs level init commands, configures Game Mode, and optionally prints intro.
void setup_game_level(command_context& ctx, const GameLevel& lvl, bool print_intro = true);

// Returns true iff all goal terms are created and all goal formulas are proven in root environment (env_stack[0]).
bool is_level_cleared(const GameLevel& lvl, const command_context& ctx);

// Interactive application entry routing between Creative Mode and Game Mode menus.
void run_app(std::istream& in, std::ostream& out, const string& games_dir = "games");
