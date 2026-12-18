#pragma once
#include "AST.h"

struct prop_abstraction{
    u_pn prop_ast;
    vector<pair<size_t, u_pn>> pv_to_fol;// (temp Pv symbol_id, original FOL subformula)
    vs_t created_pv_ids;
    size_t saved_symbol_size = 0;
    size_t saved_rule_size = 0;
    bool owns_temps = true;

    prop_abstraction() = default;
    prop_abstraction(const prop_abstraction&) = delete;
    prop_abstraction& operator=(const prop_abstraction&) = delete;
    prop_abstraction(prop_abstraction&& other) noexcept;
    prop_abstraction& operator=(prop_abstraction&& other) noexcept;
    ~prop_abstraction();

    void release_temps();
};

// Converts a 1st-order formula into a propositional formula by assigning each distinct
// atomic or quantified subformula a temporary propositional variable (stype::Pv).
prop_abstraction to_propositional_form(const node* fol_root);

// Checks whether a propositional formula is a tautology via exhaustive truth table.
bool is_tautology_truth_table(const node* prop_root);

// Checks whether a propositional formula is a tautology via Gentzen's sequent calculus (LK).
bool is_tautology_sequent(const node* prop_root);

// Converts a propositional formula to CNF using Gentzen's sequent calculus leaf clauses.
u_pn prop_to_cnf_sequent(const node* prop_root);

// Converts a 1st-order formula to CNF: abstracts to prop form -> sequent CNF -> undoes substitution.
u_pn fol_to_cnf_sequent(const node* fol_root);

// Same as fol_to_cnf_sequent, returning individual CNF clause ASTs (useful for auto / resolution).
vu_pn fol_to_cnf_clauses(const node* fol_root);
