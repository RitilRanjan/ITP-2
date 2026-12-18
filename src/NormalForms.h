#pragma once
#include "Prover.h"

// Converts a 1st-order formula AST into prenex normal CNF / DNF.
u_pn to_prenex_cnf(const node* fol_root);
u_pn to_prenex_dnf(const node* fol_root);

// Implements `auto` proof tactic: axioms -> safe quantifier stripping -> PC2 CNF clause recursion.
bool auto_prove(const node* fol_root);
