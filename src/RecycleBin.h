#pragma once
#include "Environment.h"
#include <deque>

struct SavedRuleEntry{
    size_t rule_id = 0;
    bool is_deleted = false;
    size_t lhs = 0;
    vs_t rhs;
    float priority = 0.0f;
    bool has_slots = false;
    vs_t slots;
    bool has_rev_sym = false;
    size_t rev_sym = 0;
};

struct SavedSymbolEntry{
    size_t sym_id = 0;
    bool is_deleted = false;
    string name;
    stype type = stype::on;
    bool has_rule = false;
    size_t rule_id = 0;
    bool has_cr = false;
    vector<pair<size_t, size_t>> cr_pat;
    bool has_raw = false;
    vector<pair<size_t, size_t>> raw_def;
    bool has_long = false;
    vs long_name;
    u_pn ast;
    bool has_var = false;
    var_summary var_sum;
};

struct SavedSlice{
    size_t sym_start = 0;
    size_t rule_start = 0;
    vector<SavedRuleEntry> rules;
    vector<SavedSymbolEntry> symbols;
};

struct EnvMetaSnapshot{
    size_t symbol_start = 0;
    size_t rule_start = 0;
    size_t target = static_cast<size_t>(-1);
    size_t parent_prove = static_cast<size_t>(-1);
    u_ss_t proven;
    u_ss_t assumed_vars;
};

struct PriorityDelta{
    size_t rule_id = 0;
    float old_prio = 0.0f;
    float new_prio = 0.0f;
};

enum class RecycleKind{
    DestroyedEnv,
    ReplacedAst,
    ErasedProven,
    PriorityBatch,
    CreatedSlice,
    DeletedObject
};

struct RecycleRecord{
    RecycleKind kind = RecycleKind::DestroyedEnv;
    EnvMetaSnapshot env_meta;
    SavedSlice slice;
    size_t sym_id = 0;
    u_pn ast;
    vector<size_t> frame_indices;
    vector<PriorityDelta> prios;
    size_t prev_stack_size = 0;
    vector<EnvMetaSnapshot> extra_frames;
    vector<SavedSymbolEntry> del_symbols;
    vector<SavedRuleEntry> del_rules;
    size_t del_proven_sym = static_cast<size_t>(-1);
    vector<size_t> del_proven_frames;
};

struct PermanentRecycleBin{
    std::deque<RecycleRecord> ram_stack;
    size_t swapped_out_count = 0;
    string swap_file_path;

    void push_top(RecycleRecord rec);
    RecycleRecord pop_top();
    void clear();
};

struct TempRecycleBin{
    vector<RecycleRecord> stack;

    void push(RecycleRecord rec);
    RecycleRecord pop();
    void clear();
};

struct HistoryRecord{
    string raw_cmd;
    size_t pre_sym_sz = 0;
    size_t pre_rule_sz = 0;
    size_t post_sym_sz = 0;
    size_t post_rule_sz = 0;
    vector<EnvMetaSnapshot> pre_stack;
    vector<EnvMetaSnapshot> post_stack;
    size_t perm_pushed = 0;
    bool had_created_slice = false;
};

EnvMetaSnapshot snapshot_env_meta(const environment& e);
vector<EnvMetaSnapshot> snapshot_stack_meta(const ve& stack);
void apply_env_meta(environment& dst, const EnvMetaSnapshot& snap);

SavedSlice capture_slice(size_t sym_start, size_t rule_start);
void restore_slice(const SavedSlice& slice);

void pop_active_env_recorded(ve& stack, vector<RecycleRecord>* out_destroyed = nullptr);
size_t mark_proven_and_cascade_recorded(ve& stack, size_t sym_id, vector<RecycleRecord>* out_destroyed = nullptr);

void undo_last_command(ve& env_stack, vector<HistoryRecord>& history, size_t& cursor,
                       PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin);
void redo_next_command(ve& env_stack, vector<HistoryRecord>& history, size_t& cursor,
                       PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin);
