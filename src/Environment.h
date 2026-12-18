#pragma once
#include "AST.h"
using u_ss_t = unordered_set<size_t>;
using pss = pair<string, string>;
using vpss = vector<pss>;

struct environment{
    size_t symbol_start;
    size_t rule_start;
    size_t target;
    size_t parent_prove;
    u_ss_t proven;
    u_ss_t assumed_vars;
};
using ve = vector<environment>;

enum class FormalTheory{ FOL = 0, ZFC = 1, PA = 2 };
extern FormalTheory current_theory;

string theory_to_string(FormalTheory t);
FormalTheory parse_theory(const string& s);

size_t add_rule(size_t lhs, const vs_t& rhs, float priority = 0.0f);
void initialise_production_rules(const string& second, const string& LHS);
void precompute(FormalTheory theory = FormalTheory::ZFC);

struct DependencyInfo{
    vector<size_t> sym_dep;
    vector<size_t> rule_dep;
    vector<unordered_set<size_t>> sym_rules;
};

DependencyInfo compute_dependency_info();
void compact_tables_reorganise(ve& stack);

// Environment stack lifecycle & rollback helpers
void init_root_env(ve& stack);
bool is_proven_anywhere(const ve& stack, size_t sym_id);
void push_mission_env(ve& stack, size_t target_id, size_t parent_prove_id);
void rollback_to_sizes(size_t sym_start, size_t rule_start);
void pop_active_env(ve& stack);
size_t mark_proven_and_cascade(ve& stack, size_t sym_id);
bool has_dependents_after(size_t sym_id);
void unprove_everywhere(ve& stack, size_t sym_id);
void update_rule_priority(size_t rule_id, float new_prio);
