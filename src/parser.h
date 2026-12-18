#pragma once
#include "Environment.h"

struct Earley_tuple{
    size_t rule_id;
    size_t pos;
};

u_pn parse_tokens(const vs_t& tokens, const vs_t& spaces, size_t start_symbol_id);
u_pn parse_definition(const string& input, size_t start_symbol_id);
string ast_to_string(const node* root);
