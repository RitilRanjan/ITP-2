#pragma once
#include "NormalForms.h"
#include <string>
#include <unordered_set>
#include <vector>

struct GraphSearchConfig{
    double time_limit_sec = 5.0;
    size_t space_limit = 2500;
    unordered_set<string> locked_axioms;
    unordered_set<string> locked_rules;
};

struct GraphSearchResult{
    bool proved = false;
    size_t depth_reached = 0;
    size_t generated_structures = 0;
    size_t derived_theorems = 0;
    double elapsed_sec = 0.0;
    string reason;
};

// Bounded dovetailing forward graph search (interleaves term/formula generation,
// axiom checking, Modus Ponens / chaining, Q1 instantiation, and QR1/QR2 closure).
GraphSearchResult run_graph_search(const node* goal_ast, const vector<const node*>& initial_proven,
                                   const unordered_set<size_t>& assumed_vars,
                                   const GraphSearchConfig& cfg);
