#pragma once
#include "GraphSearch.h"
#include "DefinitionExpander.h"
#include "Persistence.h"
#include <functional>
#include <istream>
#include <ostream>

using priority_prompt_fn = std::function<float(const string& rule_desc, float used_priority)>;

struct game_runtime_state{
    bool active = false;
    unordered_set<string> locked_commands;
    unordered_set<string> locked_axioms;
    unordered_set<string> locked_rules;
    vs hints;
    size_t next_hint_idx = 0;
};

struct command_context{
    ve env_stack;
    vs command_history;
    vector<HistoryRecord> undo_history;
    size_t history_cursor = 0;
    vs save_history;
    PermanentRecycleBin perm_bin;
    TempRecycleBin temp_bin;
    game_runtime_state game;
    string state_dir = "program_states";
    string history_dir = "history_files";
    bool use_color = true;
    expand_prompt_handler* prompt_handler = nullptr;
    io_prompt_handler* io_handler = nullptr;
    priority_prompt_fn priority_prompter;
    ostream* out = &std::cout;
    vector<RecycleRecord>* active_destroyed_sink = nullptr;

    command_context(){
        perm_bin.swap_file_path = "program_states/.zfc_swap.bin";
    }
};

struct parsed_command{
    string cmd;
    vs args;
    string raw_rest;// raw substring after cmd + whitespace (for cR / def_f / def_r)
};

parsed_command parse_command_line(const string& line);

// Executes one REPL command line. Returns false iff `exit` popped the root environment.
bool execute_command(command_context& ctx, const string& line);

// Runs the interactive REPL loop until EOF or root `exit`.
void run_repl(command_context& ctx, std::istream& in);
