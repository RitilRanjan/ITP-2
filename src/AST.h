#pragma once
#include "lexer.h"

using vs = vector<string>;

struct node{
    size_t origin_placeholder = static_cast<size_t>(-1);
    virtual ~node() = default;
};
using u_pn = unique_ptr<node>;
using vu_pn = vector<u_pn>;

struct Internal: public node{
    size_t rule_id;
    vu_pn children;
};
struct leaf: public node{
    size_t symbol_id;
    size_t space;// used for recovering back string input
};

struct var_summary{
    unordered_set<size_t> explicit_free;
    unordered_set<size_t> explicit_bound;
    unordered_set<size_t> implicit_free;
    unordered_set<size_t> implicit_bound;
};

struct subst_result{
    u_pn ast;
    bool satisfiability_changed = false;
};

struct ast_occurrence{
    vs_t path;
    const node* matched_node = nullptr;
};

// Global AST & precomputed variable summary registries (keyed by symbol_id / rule_id)
extern unordered_map<size_t, u_pn> ast_table;
extern unordered_map<size_t, size_t> rule_to_symbol;
extern unordered_map<size_t, size_t> symbol_to_rule;
extern unordered_map<size_t, vector<pair<size_t, size_t>>> raw_macro_defs;
extern unordered_map<size_t, vs> long_names;
extern unordered_map<size_t, var_summary> var_table;

string format_lexed_tokens(const vector<pair<size_t, size_t>>& toks);

// Basic tree utilities & comparison
u_pn copy_ast(const node* root);
size_t subtree_size(const node* root);
size_t subtree_depth(const node* root);
const node* unwrap_parens(const node* root);
bool ast_equals(const node* a, const node* b, bool unwrap = true);
bool operator==(const node& a, const node& b);
bool operator<(const node& a, const node& b);

// Pretty printing (bracket-depth color cycling) & 2D tree visualization (height-from-leaf colors)
string pretty_print_colored(const node* root, bool use_color = true);
string format_tree(const node* root, bool use_color = true);
void print_tree(const node* root, bool use_color = true);

// Variable analysis (void function populates global var_table[symbol_id])
var_summary analyze_variables(const node* root, size_t self_symbol_id = static_cast<size_t>(-1));
void compute_var_summary(size_t symbol_id);

// Variable capture & substitution (nth == 0 means all occurrences; nth >= 1 means n-th from left)
bool has_term_capture(const node* root, size_t target_var, const node* replacement_term, size_t nth = 0);
subst_result substitute_term_for_var(const node* root, size_t target_var, const node* replacement_term, size_t nth = 0);
subst_result change_free_var(const node* root, size_t old_var, size_t new_var, size_t nth = 0);
subst_result change_bound_var(const node* root, size_t old_var, size_t new_var, size_t nth = 0);
subst_result change_all_var(const node* root, size_t old_var, size_t new_var, size_t nth = 0);

// Finding and replacing n-th occurrence of a subtree
vector<ast_occurrence> find_occurrences(const node* haystack, const node* needle, bool unwrap = true);
const node* find_nth_occurrence(const node* haystack, const node* needle, size_t nth, bool unwrap = true);
u_pn replace_nth_occurrence(const node* haystack, const node* needle, const node* replacement, size_t nth = 0, bool unwrap = true);
