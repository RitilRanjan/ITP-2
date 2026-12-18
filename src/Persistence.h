#pragma once
#include "RecycleBin.h"

struct io_prompt_handler{
    virtual ~io_prompt_handler() = default;
    virtual string request_filename(const string& prompt) = 0;
    virtual bool request_confirmation(const string& prompt) = 0;
};

struct cli_io_prompt_handler: public io_prompt_handler{
    string request_filename(const string& prompt) override;
    bool request_confirmation(const string& prompt) override;
};

struct FileInfoEntry{
    string name;
    string timestamp;
};

vector<FileInfoEntry> list_saved_files(const string& dir_path, const string& ext);
bool saved_file_exists(const string& dir_path, const string& name, const string& ext);

void write_history_file(const string& dir_path, const string& name, const vs& commands);
vs read_history_file(const string& dir_path, const string& name);

string serialize_state_bytes(const ve& env_stack, const vector<HistoryRecord>& history,
                             size_t cursor, const vs& save_history,
                             const PermanentRecycleBin& perm_bin, const TempRecycleBin& temp_bin);

void deserialize_state_bytes(const string& raw,
                             ve& env_stack, vector<HistoryRecord>& history,
                             size_t& cursor, vs& save_history,
                             PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin,
                             bool enforce_theory_match = false);

string encode_base64(const string& raw);
string decode_base64(const string& b64);

void save_state_file(const string& dir_path, const string& name,
                     const ve& env_stack, const vector<HistoryRecord>& history,
                     size_t cursor, const vs& save_history,
                     const PermanentRecycleBin& perm_bin, const TempRecycleBin& temp_bin);

void load_state_file(const string& dir_path, const string& name,
                     ve& env_stack, vector<HistoryRecord>& history,
                     size_t& cursor, vs& save_history,
                     PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin,
                     bool enforce_theory_match = false);

void swap_bottom_to_disk(PermanentRecycleBin& perm_bin, size_t count);
void restore_from_disk(PermanentRecycleBin& perm_bin, size_t count);
