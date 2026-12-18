#pragma once
#include "parser.h"

vs pre_defined_terminal = {"¬", "∨", "∧", "⇒", "⇔", "∀", "∃", "ε", "ι", "⊤", "⊥", "(", ")"};
vpss pre_defined_production_rules = {
    {"P", "T | F | PF"},
    //     0,  1,  2,
    {"T", "V | ( T ) | ε V F | ι V F"},// T | C | rT | dT | rU | dU
    //     3,  4,      5,      6, 
    {"V", ""},// V | rV | dV
    {"F", "¬ F | F ∨ F | F ∧ F | F ⇒ F | F ⇔ F | (  F) | ∀ V F | ∃ V F | ⊤ | ⊥"},// F | rF | dF
    //     7,    8,      9,      10,     11,     12,     13,     14,     15, 16,
    {"PF", "( PF ) | PF ∧ PF | PF ∨ PF | PF ⇒ PF | PF ⇔ PF | ¬ PF"}// PF | PV
    //      17,      18,       19,       20,       21,       22
};

void precompute(){
    // Any other precomputation should happen in end
    using enum tokens;
    Symbol_ID curr = 0;
    for(auto& pstr:pre_defined_production_rules){
        symbol_table.emplace_back("_" + pstr.first, static_cast<tokens>(curr));
        symbol_map[pstr.first] = curr++;
    }
    for(auto& str:pre_defined_terminal){
        symbol_map[str] = symbol_table.size();
        symbol_table.emplace_back(str, Id);
    }
    curr = 0;
    for(auto& pstr:pre_defined_production_rules) initialise_production_rules(pstr.second, curr++);
    rule_table[5].scoped_var = {1};
    rule_table[6].scoped_var = {1};
    rule_table[13].scoped_var = {1};
    rule_table[14].scoped_var = {1};
}

#ifndef RUN_TESTS
int main(){
    precompute();
}
#endif

