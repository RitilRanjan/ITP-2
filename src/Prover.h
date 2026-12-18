#pragma once
#include "PropAbstraction.h"
#include "Environment.h"

// Deductive system: Logical axioms (1st-order formulas, read-only paren/P unwrapping)
bool axiom_E1(const node* formula);
bool axiom_E2(const node* formula);
bool axiom_E3(const node* formula);
bool axiom_Q1(const node* formula);
bool axiom_Q2(const node* formula);

// Deductive system: Inference rules (premises + conclusion, optional assumed free vars for QR1/QR2)
bool rule_QR1(const vector<const node*>& premises, const node* conclusion, const u_ss_t& assumed_vars = {});
bool rule_QR2(const vector<const node*>& premises, const node* conclusion, const u_ss_t& assumed_vars = {});
bool rule_PC(const vector<const node*>& premises, const node* conclusion);
bool rule_PC1(const vector<const node*>& premises, const node* conclusion);
bool rule_PC2(const vector<const node*>& premises, const node* conclusion);

// Non-logical ZFC axioms and axiom schemas (primitive FOL {∈, =, quantifiers, connectives})
bool zfc_extension(const node* formula);
bool zfc_regularity(const node* formula);
bool zfc_specification(const node* formula);
bool zfc_pairing(const node* formula);
bool zfc_union(const node* formula);
bool zfc_power(const node* formula);
bool zfc_infinity(const node* formula);
bool zfc_replacement(const node* formula);
bool zfc_choice(const node* formula);

// Non-logical Peano Arithmetic axioms & schema (primitive FOL + {0, S})
bool pa_1(const node* formula);
bool pa_2(const node* formula);
bool pa_ind(const node* formula);

// Dispatchers by axiom / rule name (throws runtime_error on unknown or theory-disabled name)
bool check_logical_axiom(const string& name, const node* formula);
bool check_zfc_axiom(const string& name, const node* formula);
bool check_pa_axiom(const string& name, const node* formula);
bool check_axiom(const string& name, const node* formula);
bool check_inference_rule(const string& name, const vector<const node*>& premises, const node* conclusion, const u_ss_t& assumed_vars = {});
bool matches_any_axiom(const node* formula);
