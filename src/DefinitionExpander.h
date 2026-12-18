#pragma once
#include "parser.h"

struct expand_prompt_handler{
    virtual ~expand_prompt_handler() = default;
    virtual string request_placeholder_input(size_t ph_id) = 0;
    virtual bool confirm_variable_capture(const string& message) = 0;
};

struct cli_expand_prompt_handler: public expand_prompt_handler{
    string request_placeholder_input(size_t ph_id) override;
    bool confirm_variable_capture(const string& message) override;
};

struct expansion_match{
    size_t macro_id = static_cast<size_t>(-1);
    vs_t path;
    const node* matched_node = nullptr;
    size_t repetition_count = 0;
    unordered_map<size_t, const node*> standard_bindings;
    unordered_map<size_t, vector<const node*>> distinct_sequences;
};

// Repetition & macro creation helpers (cR / def_f / def_r grammar + validation)
size_t register_repetition(const string& name, const string& pattern, float priority = 0.0f);
size_t register_macro(const string& nick, const string& lhs_nt, const string& signature,
                      const string& def_str, stype kind, float priority = 0.0f);

// Matching & AST-to-AST macro expansion (fold / unfold)
vector<expansion_match> find_macro_occurrences(const node* target, size_t macro_id);

subst_result expand_macro_occurrence(const node* target, const expansion_match& match,
                                     expand_prompt_handler* prompt = nullptr);

// nth == 0 expands all occurrences (post-order); nth >= 1 expands n-th occurrence from the left.
subst_result expand_nth_macro(const node* target, size_t macro_id, size_t nth = 0,
                              expand_prompt_handler* prompt = nullptr);

// Verifies whether expanding macro_id (or auto-detected macro) at nth (or any matching) in folded produces unfolded.
bool matches_unfolding(const node* folded, const node* unfolded,
                       size_t macro_id = static_cast<size_t>(-1), size_t nth = 0);

// Schema instantiation (`is` command): checks compatible placeholder signatures & instantiates n-th (0 = all).
bool are_names_similar(size_t schema_id, size_t concrete_id);
subst_result instantiate_schema_nth(const node* target, size_t schema_id, size_t concrete_id, size_t nth = 0);
