#include "Persistence.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559, "IEEE-754 32-bit float required");

namespace fs = std::filesystem;

string cli_io_prompt_handler::request_filename(const string& prompt){
    std::cout << prompt << std::flush;
    string line;
    if(!std::getline(std::cin, line)) return "";
    size_t l = 0, r = line.size();
    while(l < r && (line[l] == ' ' || line[l] == '\t' || line[l] == '\r')) ++l;
    while(r > l && (line[r - 1] == ' ' || line[r - 1] == '\t' || line[r - 1] == '\r')) --r;
    return line.substr(l, r - l);
}

bool cli_io_prompt_handler::request_confirmation(const string& prompt){
    std::cout << prompt << " (y/n): " << std::flush;
    string ans;
    if(!std::getline(std::cin, ans)) return false;
    for(char& c:ans) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ans == "y" || ans == "yes";
}

static fs::path resolve_safe_path(const string& dir_path, const string& name, const string& ext){
    if(name.empty()) throw runtime_error("File name cannot be empty");
    if(name.find('/') != string::npos || name.find('\\') != string::npos || name.find("..") != string::npos)
        throw runtime_error("Invalid file name: " + name);
    string fname = name;
    if(fname.size() < ext.size() || fname.compare(fname.size() - ext.size(), ext.size(), ext) != 0)
        fname += ext;
    return fs::path(dir_path) / fname;
}

static string format_file_time(fs::file_time_type ftime){
    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
    std::time_t cftime = std::chrono::system_clock::to_time_t(sctp);
    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &cftime);
#else
    localtime_r(&cftime, &tm_buf);
#endif
    char buf[32];
    if(std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_buf) == 0) return "unknown";
    return string(buf);
}

vector<FileInfoEntry> list_saved_files(const string& dir_path, const string& ext){
    vector<FileInfoEntry> out;
    if(!fs::exists(dir_path)) return out;
    for(const auto& entry:fs::directory_iterator(dir_path)){
        if(!entry.is_regular_file()) continue;
        string fname = entry.path().filename().string();
        if(fname.size() >= ext.size() && fname.compare(fname.size() - ext.size(), ext.size(), ext) == 0){
            string base = fname.substr(0, fname.size() - ext.size());
            out.push_back(FileInfoEntry{base, format_file_time(entry.last_write_time())});
        }
    }
    std::sort(out.begin(), out.end(), [](const FileInfoEntry& a, const FileInfoEntry& b){
        return a.name < b.name;
    });
    return out;
}

bool saved_file_exists(const string& dir_path, const string& name, const string& ext){
    fs::path p = resolve_safe_path(dir_path, name, ext);
    return fs::exists(p);
}

struct Utf8LatexPair{const char* utf8; const char* latex;};
static const Utf8LatexPair kMathLatexMap[] = {
    {"⊥", "\\bot"}, {"⊤", "\\top"}, {"¬", "\\neg"}, {"∧", "\\land"}, {"∨", "\\lor"},
    {"⇒", "\\Rightarrow"}, {"⇔", "\\Leftrightarrow"}, {"→", "\\to"}, {"↔", "\\leftrightarrow"},
    {"∀", "\\forall"}, {"∃", "\\exists"}, {"∈", "\\in"}, {"∉", "\\notin"},
    {"ε", "\\varepsilon"}, {"ι", "\\iota"}, {"⊆", "\\subseteq"}, {"⊂", "\\subset"},
    {"⊇", "\\supseteq"}, {"⊃", "\\supset"}, {"∪", "\\cup"}, {"∩", "\\cap"},
    {"∅", "\\emptyset"}, {"≠", "\\neq"}, {"≤", "\\le"}, {"≥", "\\ge"},
    {"⟨", "\\langle"}, {"⟩", "\\rangle"}, {"×", "\\times"}, {"⊕", "\\oplus"},
    {"⊢", "\\vdash"}, {"⊨", "\\models"},
    {"Φ", "\\Phi"}, {"Ψ", "\\Psi"}, {"Γ", "\\Gamma"}, {"Δ", "\\Delta"},
    {"Θ", "\\Theta"}, {"Λ", "\\Lambda"}, {"Σ", "\\Sigma"}, {"Ω", "\\Omega"},
    {"α", "\\alpha"}, {"β", "\\beta"}, {"γ", "\\gamma"}, {"δ", "\\delta"},
    {"λ", "\\lambda"}, {"μ", "\\mu"}, {"φ", "\\varphi"}, {"ψ", "\\psi"},
    {"{", "\\{"}, {"}", "\\}"}
};

static string token_to_latex(const string& tok){
    string out;
    bool need_space = false;
    size_t i = 0;
    while(i < tok.size()){
        bool matched = false;
        for(const auto& entry:kMathLatexMap){
            size_t len = std::strlen(entry.utf8);
            if(i + len <= tok.size() && tok.compare(i, len, entry.utf8) == 0){
                if(need_space) out.push_back(' ');
                out += entry.latex;
                size_t lsz = std::strlen(entry.latex);
                unsigned char lc = static_cast<unsigned char>(entry.latex[lsz - 1]);
                need_space = (std::isalpha(lc) != 0);
                i += len;
                matched = true;
                break;
            }
        }
        if(matched) continue;
        char c = tok[i++];
        if(need_space && std::isalnum(static_cast<unsigned char>(c))) out.push_back(' ');
        need_space = false;
        if(c == '_') out += "\\_";
        else if(c == '\\') out += "\\textbackslash{}";
        else if(c == '%' || c == '#' || c == '&' || c == '$'){out.push_back('\\'); out.push_back(c);}
        else if(c == '^') out += "\\^{}";
        else if(c == '~') out += "\\~{}";
        else out.push_back(c);
    }
    return out;
}

static string tokens_to_latex(const vs& toks){
    static const char* LATEX_PAREN_COLORS[6] = {"red", "green", "blue", "magenta", "teal", "orange"};
    string out;
    size_t depth = 0;
    for(size_t i = 0; i < toks.size(); ++i){
        if(i > 0) out.push_back(' ');
        if(toks[i] == "("){
            out += string("\\textcolor{") + LATEX_PAREN_COLORS[depth % 6] + "}{(}";
            ++depth;
        }else if(toks[i] == ")"){
            if(depth > 0) --depth;
            out += string("\\textcolor{") + LATEX_PAREN_COLORS[depth % 6] + "}{)}";
        }else{
            out += token_to_latex(toks[i]);
        }
    }
    return out;
}

static string raw_expr_to_latex(const string& expr){
    vs toks;
    for(const auto& p:split(expr)) toks.push_back(p.second);
    return tokens_to_latex(toks);
}

static fs::path resolve_companion_md_path(const string& dir_path, const string& name, const string& primary_ext){
    string stem = name;
    if(stem.size() > primary_ext.size() && stem.compare(stem.size() - primary_ext.size(), primary_ext.size(), primary_ext) == 0)
        stem.resize(stem.size() - primary_ext.size());
    return resolve_safe_path(dir_path, stem, ".md");
}

static void write_history_markdown(std::ostream& os, const vs& commands){
    for(size_t idx = 0; idx < commands.size(); ++idx){
        const string& cmd = commands[idx];
        size_t pos = 0;
        while(pos < cmd.size() && (cmd[pos] == ' ' || cmd[pos] == '\t')) ++pos;
        if(pos >= cmd.size()) continue;
        size_t op_end = pos;
        while(op_end < cmd.size() && cmd[op_end] != ' ' && cmd[op_end] != '\t') ++op_end;
        string op = cmd.substr(pos, op_end - pos);
        os << (idx + 1) << ". `" << op << "` ";
        if(op == "def_f" || op == "def_r"){
            size_t p = op_end;
            while(p < cmd.size() && (cmd[p] == ' ' || cmd[p] == '\t')) ++p;
            size_t n_end = p;
            while(n_end < cmd.size() && cmd[n_end] != ' ' && cmd[n_end] != '\t') ++n_end;
            string nick = cmd.substr(p, n_end - p);
            os << "`" << nick << "`";
            size_t q1 = cmd.find('"', n_end);
            if(q1 != string::npos){
                size_t q2 = cmd.find('"', q1 + 1);
                if(q2 != string::npos){
                    string sig = cmd.substr(q1 + 1, q2 - q1 - 1);
                    string def = cmd.substr(q2 + 1);
                    string sig_ltx = raw_expr_to_latex(sig);
                    string def_ltx = raw_expr_to_latex(def);
                    if(!sig_ltx.empty()) os << " — name: $" << sig_ltx << "$";
                    if(!def_ltx.empty()) os << " — def: $" << def_ltx << "$";
                    else os << " — *(schema)*";
                    os << "\n";
                    continue;
                }
            }
            string def = (n_end < cmd.size()) ? cmd.substr(n_end) : "";
            string def_ltx = raw_expr_to_latex(def);
            if(!def_ltx.empty()) os << " — def: $" << def_ltx << "$";
            else os << " — *(schema)*";
            os << "\n";
        }else if(op == "cR"){
            size_t p = op_end;
            while(p < cmd.size() && (cmd[p] == ' ' || cmd[p] == '\t')) ++p;
            size_t n_end = p;
            while(n_end < cmd.size() && cmd[n_end] != ' ' && cmd[n_end] != '\t') ++n_end;
            string nick = cmd.substr(p, n_end - p);
            string pat = (n_end < cmd.size()) ? cmd.substr(n_end) : "";
            string pat_ltx = raw_expr_to_latex(pat);
            os << "`" << nick << "`";
            if(!pat_ltx.empty()) os << " — pattern: $" << pat_ltx << "$";
            os << "\n";
        }else{
            string rest = (op_end < cmd.size()) ? cmd.substr(op_end) : "";
            size_t rpos = 0;
            while(rpos < rest.size() && (rest[rpos] == ' ' || rest[rpos] == '\t')) ++rpos;
            if(rpos < rest.size()) os << "`" << rest.substr(rpos) << "`";
            os << "\n";
        }
    }
}

void write_history_file(const string& dir_path, const string& name, const vs& commands){
    fs::create_directories(dir_path);
    fs::path p = resolve_safe_path(dir_path, name, ".zfch");
    std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
    if(!ofs) throw runtime_error("Failed to open history file for writing: " + p.string());
    ofs << "# THEORY: " << theory_to_string(current_theory) << "\n";
    for(const string& cmd:commands) ofs << cmd << "\n";
    if(!ofs) throw runtime_error("Failed while writing history file: " + p.string());

    fs::path md_p = resolve_companion_md_path(dir_path, name, ".zfch");
    std::ofstream mfs(md_p, std::ios::binary | std::ios::trunc);
    if(mfs){
        mfs << "# Command History: " << name << "\n\n";
        mfs << "- Theory: " << theory_to_string(current_theory) << "\n\n";
        mfs << "## Steps\n";
        write_history_markdown(mfs, commands);
        mfs << "\n## Raw Commands\n```itp\n";
        for(const string& cmd:commands) mfs << cmd << "\n";
        mfs << "```\n";
    }
}

vs read_history_file(const string& dir_path, const string& name){
    fs::path p = resolve_safe_path(dir_path, name, ".zfch");
    if(!fs::exists(p)) throw runtime_error("History file not found: " + p.string());
    std::ifstream ifs(p, std::ios::binary);
    if(!ifs) throw runtime_error("Failed to open history file: " + p.string());
    vs out;
    string line;
    bool first_line = true;
    while(std::getline(ifs, line)){
        if(!line.empty() && line.back() == '\r') line.pop_back();
        if(first_line){
            first_line = false;
            const string prefix = "# THEORY: ";
            if(line.rfind(prefix, 0) == 0){
                FormalTheory ft = parse_theory(line.substr(prefix.size()));
                if(ft != current_theory){
                    throw runtime_error("History file '" + name + "' uses " + theory_to_string(ft) +
                                        " theory, but active session uses " + theory_to_string(current_theory));
                }
                continue;
            }
        }
        out.push_back(line);
    }
    return out;
}

// ======================= Versioned Binary Serializer ("ZFC1") =======================

static inline void encode_u32_le(uint32_t v, unsigned char out[4]){
    for(int i=0; i<4; ++i) out[i] = static_cast<unsigned char>((v >> (i * 8)) & 0xFFu);
}
static inline void encode_u64_le(uint64_t v, unsigned char out[8]){
    for(int i=0; i<8; ++i) out[i] = static_cast<unsigned char>((v >> (i * 8)) & 0xFFu);
}
static inline uint32_t decode_u32_le(const unsigned char in[4]){
    uint32_t v = 0;
    for(int i=0; i<4; ++i) v |= static_cast<uint32_t>(in[i]) << (i * 8);
    return v;
}
static inline uint64_t decode_u64_le(const unsigned char in[8]){
    uint64_t v = 0;
    for(int i=0; i<8; ++i) v |= static_cast<uint64_t>(in[i]) << (i * 8);
    return v;
}

struct BinWriter{
    string buf;

    void w_bytes(const void* data, size_t n){
        buf.append(static_cast<const char*>(data), n);
    }
    void w_u8(uint8_t v){ w_bytes(&v, sizeof(v)); }
    void w_bool(bool b){ w_u8(b ? 1 : 0); }
    void w_u32(uint32_t v){
        unsigned char b[4];
        encode_u32_le(v, b);
        w_bytes(b, 4);
    }
    void w_u64(uint64_t v){
        unsigned char b[8];
        encode_u64_le(v, b);
        w_bytes(b, 8);
    }
    void w_float(float f){
        uint32_t bits = 0;
        std::memcpy(&bits, &f, sizeof(bits));
        w_u32(bits);
    }
    void w_str(const string& s){
        w_u64(s.size());
        if(!s.empty()) w_bytes(s.data(), s.size());
    }
    void w_u64_vec(const vs_t& v){
        w_u64(v.size());
        for(size_t x:v) w_u64(x);
    }
    void w_u64_set(const u_ss_t& s){
        w_u64(s.size());
        for(size_t x:s) w_u64(x);
    }
    void w_str_vec(const vs& v){
        w_u64(v.size());
        for(const string& s:v) w_str(s);
    }
};

struct BinReader{
    const char* data = nullptr;
    size_t size = 0;
    size_t pos = 0;

    void r_bytes(void* dst, size_t n){
        if(pos + n > size) throw runtime_error("Unexpected end of binary state data");
        std::memcpy(dst, data + pos, n);
        pos += n;
    }
    uint8_t r_u8(){ uint8_t v = 0; r_bytes(&v, sizeof(v)); return v; }
    bool r_bool(){ return r_u8() != 0; }
    uint32_t r_u32(){
        unsigned char b[4];
        r_bytes(b, 4);
        return decode_u32_le(b);
    }
    uint64_t r_u64(){
        unsigned char b[8];
        r_bytes(b, 8);
        return decode_u64_le(b);
    }
    float r_float(){
        uint32_t bits = r_u32();
        float f = 0.0f;
        std::memcpy(&f, &bits, sizeof(f));
        return f;
    }
    string r_str(){
        size_t len = static_cast<size_t>(r_u64());
        if(pos + len > size) throw runtime_error("Corrupt string length in binary state data");
        string s(data + pos, len);
        pos += len;
        return s;
    }
    vs_t r_u64_vec(){
        size_t n = static_cast<size_t>(r_u64());
        vs_t out; out.reserve(n);
        for(size_t i=0; i<n; ++i) out.push_back(static_cast<size_t>(r_u64()));
        return out;
    }
    u_ss_t r_u64_set(){
        size_t n = static_cast<size_t>(r_u64());
        u_ss_t out;
        for(size_t i=0; i<n; ++i) out.insert(static_cast<size_t>(r_u64()));
        return out;
    }
    vs r_str_vec(){
        size_t n = static_cast<size_t>(r_u64());
        vs out; out.reserve(n);
        for(size_t i=0; i<n; ++i) out.push_back(r_str());
        return out;
    }
};

static void write_ast_bin(BinWriter& w, const node* n){
    if(!n){ w.w_u8(0); return; }
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        w.w_u8(2);
        w.w_u64(lf->origin_placeholder);
        w.w_u64(lf->symbol_id);
        w.w_u64(lf->space);
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    w.w_u8(1);
    w.w_u64(in->origin_placeholder);
    w.w_u64(in->rule_id);
    w.w_u64(in->children.size());
    for(const auto& ch:in->children) write_ast_bin(w, ch.get());
}

static u_pn read_ast_bin(BinReader& r){
    uint8_t tag = r.r_u8();
    if(tag == 0) return nullptr;
    size_t orig_ph = static_cast<size_t>(r.r_u64());
    if(tag == 2){
        auto lf = std::make_unique<leaf>();
        lf->origin_placeholder = orig_ph;
        lf->symbol_id = static_cast<size_t>(r.r_u64());
        lf->space = static_cast<size_t>(r.r_u64());
        return lf;
    }
    if(tag == 1){
        auto in = std::make_unique<Internal>();
        in->origin_placeholder = orig_ph;
        in->rule_id = static_cast<size_t>(r.r_u64());
        size_t n = static_cast<size_t>(r.r_u64());
        in->children.reserve(n);
        for(size_t i=0; i<n; ++i) in->children.push_back(read_ast_bin(r));
        return in;
    }
    throw runtime_error("Unknown AST node tag in binary state");
}

static void write_var_summary(BinWriter& w, const var_summary& vs){
    w.w_u64_set(vs.explicit_free);
    w.w_u64_set(vs.explicit_bound);
    w.w_u64_set(vs.implicit_free);
    w.w_u64_set(vs.implicit_bound);
}

static var_summary read_var_summary(BinReader& r){
    var_summary vs;
    vs.explicit_free = r.r_u64_set();
    vs.explicit_bound = r.r_u64_set();
    vs.implicit_free = r.r_u64_set();
    vs.implicit_bound = r.r_u64_set();
    return vs;
}

static void write_env_meta(BinWriter& w, const EnvMetaSnapshot& m){
    w.w_u64(m.symbol_start);
    w.w_u64(m.rule_start);
    w.w_u64(m.target);
    w.w_u64(m.parent_prove);
    w.w_u64_set(m.proven);
    w.w_u64_set(m.assumed_vars);
}

static EnvMetaSnapshot read_env_meta(BinReader& r){
    EnvMetaSnapshot m;
    m.symbol_start = static_cast<size_t>(r.r_u64());
    m.rule_start = static_cast<size_t>(r.r_u64());
    m.target = static_cast<size_t>(r.r_u64());
    m.parent_prove = static_cast<size_t>(r.r_u64());
    m.proven = r.r_u64_set();
    m.assumed_vars = r.r_u64_set();
    return m;
}

static void write_rule_entry(BinWriter& w, const SavedRuleEntry& re){
    w.w_u64(re.rule_id);
    w.w_bool(re.is_deleted);
    if(re.is_deleted) return;
    w.w_u64(re.lhs);
    w.w_u64_vec(re.rhs);
    w.w_float(re.priority);
    w.w_bool(re.has_slots);
    if(re.has_slots) w.w_u64_vec(re.slots);
    w.w_bool(re.has_rev_sym);
    if(re.has_rev_sym) w.w_u64(re.rev_sym);
}

static SavedRuleEntry read_rule_entry(BinReader& r, uint32_t ver){
    SavedRuleEntry re;
    re.rule_id = static_cast<size_t>(r.r_u64());
    if(ver >= 3){
        re.is_deleted = r.r_bool();
        if(re.is_deleted) return re;
    }
    re.lhs = static_cast<size_t>(r.r_u64());
    re.rhs = r.r_u64_vec();
    re.priority = r.r_float();
    re.has_slots = r.r_bool();
    if(re.has_slots) re.slots = r.r_u64_vec();
    re.has_rev_sym = r.r_bool();
    if(re.has_rev_sym) re.rev_sym = static_cast<size_t>(r.r_u64());
    return re;
}

static void write_symbol_entry(BinWriter& w, const SavedSymbolEntry& se){
    w.w_u64(se.sym_id);
    w.w_bool(se.is_deleted);
    w.w_u32(static_cast<uint32_t>(se.type));
    if(se.is_deleted) return;
    w.w_str(se.name);
    w.w_bool(se.has_rule);
    if(se.has_rule) w.w_u64(se.rule_id);
    w.w_bool(se.has_cr);
    if(se.has_cr){
        w.w_u64(se.cr_pat.size());
        for(const auto& [sp, sym]:se.cr_pat){ w.w_u64(sp); w.w_u64(sym); }
    }
    w.w_bool(se.has_raw);
    if(se.has_raw){
        w.w_u64(se.raw_def.size());
        for(const auto& [sp, sym]:se.raw_def){ w.w_u64(sp); w.w_u64(sym); }
    }
    w.w_bool(se.has_long);
    if(se.has_long) w.w_str_vec(se.long_name);
    write_ast_bin(w, se.ast.get());
    w.w_bool(se.has_var);
    if(se.has_var) write_var_summary(w, se.var_sum);
}

static SavedSymbolEntry read_symbol_entry(BinReader& r, uint32_t ver, vector<pair<size_t, string>>* legacy_raw = nullptr){
    SavedSymbolEntry se;
    se.sym_id = static_cast<size_t>(r.r_u64());
    if(ver >= 3){
        se.is_deleted = r.r_bool();
        se.type = static_cast<stype>(r.r_u32());
        if(se.is_deleted) return se;
        se.name = r.r_str();
    }else{
        se.name = r.r_str();
        se.type = static_cast<stype>(r.r_u32());
    }
    se.has_rule = r.r_bool();
    if(se.has_rule) se.rule_id = static_cast<size_t>(r.r_u64());
    se.has_cr = r.r_bool();
    if(se.has_cr){
        size_t n = static_cast<size_t>(r.r_u64());
        se.cr_pat.reserve(n);
        for(size_t i=0; i<n; ++i){
            size_t sp = static_cast<size_t>(r.r_u64());
            size_t sym = static_cast<size_t>(r.r_u64());
            se.cr_pat.emplace_back(sp, sym);
        }
    }
    se.has_raw = r.r_bool();
    if(se.has_raw){
        if(ver >= 3){
            size_t n = static_cast<size_t>(r.r_u64());
            se.raw_def.reserve(n);
            for(size_t i=0; i<n; ++i){
                size_t sp = static_cast<size_t>(r.r_u64());
                size_t sym = static_cast<size_t>(r.r_u64());
                se.raw_def.emplace_back(sp, sym);
            }
        }else{
            string raw_str = r.r_str();
            if(legacy_raw) legacy_raw->emplace_back(se.sym_id, std::move(raw_str));
            se.has_raw = false;
        }
    }
    se.has_long = r.r_bool();
    if(se.has_long) se.long_name = r.r_str_vec();
    se.ast = read_ast_bin(r);
    se.has_var = r.r_bool();
    if(se.has_var) se.var_sum = read_var_summary(r);
    return se;
}

static void write_slice(BinWriter& w, const SavedSlice& sl){
    w.w_u64(sl.sym_start);
    w.w_u64(sl.rule_start);
    w.w_u64(sl.rules.size());
    for(const auto& re:sl.rules) write_rule_entry(w, re);
    w.w_u64(sl.symbols.size());
    for(const auto& se:sl.symbols) write_symbol_entry(w, se);
}

static SavedSlice read_slice(BinReader& r, uint32_t ver, vector<pair<size_t, string>>* legacy_raw = nullptr){
    SavedSlice sl;
    sl.sym_start = static_cast<size_t>(r.r_u64());
    sl.rule_start = static_cast<size_t>(r.r_u64());
    size_t rn = static_cast<size_t>(r.r_u64());
    sl.rules.reserve(rn);
    for(size_t i=0; i<rn; ++i) sl.rules.push_back(read_rule_entry(r, ver));
    size_t sn = static_cast<size_t>(r.r_u64());
    sl.symbols.reserve(sn);
    for(size_t i=0; i<sn; ++i) sl.symbols.push_back(read_symbol_entry(r, ver, legacy_raw));
    return sl;
}

static void write_recycle_record(BinWriter& w, const RecycleRecord& rec){
    w.w_u32(static_cast<uint32_t>(rec.kind));
    if(rec.kind == RecycleKind::DestroyedEnv){
        write_env_meta(w, rec.env_meta);
        write_slice(w, rec.slice);
    }else if(rec.kind == RecycleKind::ReplacedAst){
        w.w_u64(rec.sym_id);
        write_ast_bin(w, rec.ast.get());
    }else if(rec.kind == RecycleKind::ErasedProven){
        w.w_u64(rec.sym_id);
        w.w_u64_vec(rec.frame_indices);
    }else if(rec.kind == RecycleKind::PriorityBatch){
        w.w_u64(rec.prios.size());
        for(const auto& p:rec.prios){
            w.w_u64(p.rule_id);
            w.w_float(p.old_prio);
            w.w_float(p.new_prio);
        }
    }else if(rec.kind == RecycleKind::CreatedSlice){
        w.w_u64(rec.prev_stack_size);
        w.w_u64(rec.extra_frames.size());
        for(const auto& ef:rec.extra_frames) write_env_meta(w, ef);
        write_slice(w, rec.slice);
    }else if(rec.kind == RecycleKind::DeletedObject){
        w.w_u64(rec.del_symbols.size());
        for(const auto& se:rec.del_symbols) write_symbol_entry(w, se);
        w.w_u64(rec.del_rules.size());
        for(const auto& re:rec.del_rules) write_rule_entry(w, re);
        w.w_u64(rec.del_proven_sym);
        w.w_u64_vec(rec.del_proven_frames);
    }
}

static RecycleRecord read_recycle_record(BinReader& r, uint32_t ver){
    RecycleRecord rec;
    rec.kind = static_cast<RecycleKind>(r.r_u32());
    if(rec.kind == RecycleKind::DestroyedEnv){
        rec.env_meta = read_env_meta(r);
        rec.slice = read_slice(r, ver);
    }else if(rec.kind == RecycleKind::ReplacedAst){
        rec.sym_id = static_cast<size_t>(r.r_u64());
        rec.ast = read_ast_bin(r);
    }else if(rec.kind == RecycleKind::ErasedProven){
        rec.sym_id = static_cast<size_t>(r.r_u64());
        rec.frame_indices = r.r_u64_vec();
    }else if(rec.kind == RecycleKind::PriorityBatch){
        size_t n = static_cast<size_t>(r.r_u64());
        rec.prios.reserve(n);
        for(size_t i=0; i<n; ++i){
            PriorityDelta p;
            p.rule_id = static_cast<size_t>(r.r_u64());
            p.old_prio = r.r_float();
            p.new_prio = r.r_float();
            rec.prios.push_back(p);
        }
    }else if(rec.kind == RecycleKind::CreatedSlice){
        rec.prev_stack_size = static_cast<size_t>(r.r_u64());
        size_t fn = static_cast<size_t>(r.r_u64());
        rec.extra_frames.reserve(fn);
        for(size_t i=0; i<fn; ++i) rec.extra_frames.push_back(read_env_meta(r));
        rec.slice = read_slice(r, ver);
    }else if(rec.kind == RecycleKind::DeletedObject){
        size_t sn = static_cast<size_t>(r.r_u64());
        rec.del_symbols.reserve(sn);
        for(size_t i=0; i<sn; ++i) rec.del_symbols.push_back(read_symbol_entry(r, ver));
        size_t rn = static_cast<size_t>(r.r_u64());
        rec.del_rules.reserve(rn);
        for(size_t i=0; i<rn; ++i) rec.del_rules.push_back(read_rule_entry(r, ver));
        rec.del_proven_sym = static_cast<size_t>(r.r_u64());
        rec.del_proven_frames = r.r_u64_vec();
    }else{
        throw runtime_error("Unknown RecycleKind in binary state");
    }
    return rec;
}

static void write_history_record(BinWriter& w, const HistoryRecord& h){
    w.w_str(h.raw_cmd);
    w.w_u64(h.pre_sym_sz);
    w.w_u64(h.pre_rule_sz);
    w.w_u64(h.post_sym_sz);
    w.w_u64(h.post_rule_sz);
    w.w_u64(h.pre_stack.size());
    for(const auto& m:h.pre_stack) write_env_meta(w, m);
    w.w_u64(h.post_stack.size());
    for(const auto& m:h.post_stack) write_env_meta(w, m);
    w.w_u64(h.perm_pushed);
    w.w_bool(h.had_created_slice);
}

static HistoryRecord read_history_record(BinReader& r){
    HistoryRecord h;
    h.raw_cmd = r.r_str();
    h.pre_sym_sz = static_cast<size_t>(r.r_u64());
    h.pre_rule_sz = static_cast<size_t>(r.r_u64());
    h.post_sym_sz = static_cast<size_t>(r.r_u64());
    h.post_rule_sz = static_cast<size_t>(r.r_u64());
    size_t n1 = static_cast<size_t>(r.r_u64());
    h.pre_stack.reserve(n1);
    for(size_t i=0; i<n1; ++i) h.pre_stack.push_back(read_env_meta(r));
    size_t n2 = static_cast<size_t>(r.r_u64());
    h.post_stack.reserve(n2);
    for(size_t i=0; i<n2; ++i) h.post_stack.push_back(read_env_meta(r));
    h.perm_pushed = static_cast<size_t>(r.r_u64());
    h.had_created_slice = r.r_bool();
    return h;
}

string serialize_state_bytes(const ve& env_stack, const vector<HistoryRecord>& history,
                             size_t cursor, const vs& save_history,
                             const PermanentRecycleBin& perm_bin, const TempRecycleBin& temp_bin){
    BinWriter w;
    const char magic[4] = {'Z', 'F', 'C', '1'};
    w.w_bytes(magic, 4);
    w.w_u32(3);
    w.w_u8(static_cast<uint8_t>(current_theory));

    w.w_u64(pre_defined_map.size());
    for(const auto& [k, v]:pre_defined_map){ w.w_str(k); w.w_u64(v); }
    SavedSlice full_globals = capture_slice(0, 0);
    write_slice(w, full_globals);

    w.w_u64(env_stack.size());
    for(const auto& e:env_stack) write_env_meta(w, snapshot_env_meta(e));

    w.w_u64(history.size());
    for(const auto& h:history) write_history_record(w, h);
    w.w_u64(cursor);
    w.w_str_vec(save_history);

    w.w_u64(perm_bin.swapped_out_count);
    w.w_str(perm_bin.swap_file_path.empty() ? "" : fs::path(perm_bin.swap_file_path).generic_string());
    w.w_u64(perm_bin.ram_stack.size());
    for(const auto& rec:perm_bin.ram_stack) write_recycle_record(w, rec);

    w.w_u64(temp_bin.stack.size());
    for(const auto& rec:temp_bin.stack) write_recycle_record(w, rec);
    return w.buf;
}

void save_state_file(const string& dir_path, const string& name,
                     const ve& env_stack, const vector<HistoryRecord>& history,
                     size_t cursor, const vs& save_history,
                     const PermanentRecycleBin& perm_bin, const TempRecycleBin& temp_bin){
    fs::create_directories(dir_path);
    fs::path p = resolve_safe_path(dir_path, name, ".zfcstate");
    string bytes = serialize_state_bytes(env_stack, history, cursor, save_history, perm_bin, temp_bin);

    std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
    if(!ofs) throw runtime_error("Failed to open state file for writing: " + p.string());
    ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if(!ofs) throw runtime_error("Failed writing state file: " + p.string());

    // Write human-readable Markdown companion summary (<name>.md) alongside the lossless binary snapshot.
    fs::path md_p = resolve_companion_md_path(dir_path, name, ".zfcstate");
    std::ofstream mfs(md_p, std::ios::binary | std::ios::trunc);
    if(mfs){
        mfs << "# Program State: " << name << "\n\n";
        mfs << "- Theory: " << theory_to_string(current_theory) << "\n";
        mfs << "- Environments: " << env_stack.size() << "\n";
        mfs << "- History Cursor: " << cursor << " / " << history.size() << "\n";
        mfs << "- Recycle Bins: perm_ram=" << perm_bin.ram_stack.size()
            << ", swapped=" << perm_bin.swapped_out_count
            << ", temp=" << temp_bin.stack.size() << "\n\n";
        for(size_t ei = 0; ei < env_stack.size(); ++ei){
            const environment& env = env_stack[ei];
            size_t s0 = env.symbol_start;
            size_t s1 = (ei + 1 < env_stack.size()) ? env_stack[ei + 1].symbol_start : symbol_table.size();
            mfs << "## Environment " << ei << (ei == 0 ? " (root)" : "") << "\n";
            if(ei > 0 && env.target < symbol_table.size())
                mfs << "- Target: `" << symbol_table[env.target].name << "`\n";
            for(size_t sid = s0; sid < s1; ++sid){
                if(symbol_table[sid].name.empty()) continue;
                mfs << "- `" << symbol_table[sid].name << "`";
                if(auto lit = long_names.find(sid); lit != long_names.end() && !lit->second.empty()){
                    mfs << " (name: $" << tokens_to_latex(lit->second) << "$)";
                }else if(auto pit = cr_patterns.find(sid); pit != cr_patterns.end() && !pit->second.empty()){
                    vs pt;
                    for(const auto& p:pit->second) pt.push_back(symbol_table[p.second].name);
                    mfs << " (pattern: $" << tokens_to_latex(pt) << "$)";
                }
                if(auto ait = ast_table.find(sid); ait != ast_table.end() && ait->second)
                    mfs << " := $" << raw_expr_to_latex(pretty_print_colored(ait->second.get(), false)) << "$";
                else if(auto rit = raw_macro_defs.find(sid); rit != raw_macro_defs.end() && !rit->second.empty())
                    mfs << " := $" << raw_expr_to_latex(format_lexed_tokens(rit->second)) << "$";
                mfs << "\n";
            }
            if(!env.proven.empty()){
                mfs << "- Proven Formulas:";
                for(size_t pid:env.proven) mfs << " `" << symbol_table[pid].name << "`";
                mfs << "\n";
            }
            mfs << "\n";
        }
        if(!save_history.empty()){
            mfs << "## Saved Command History\n";
            write_history_markdown(mfs, save_history);
            mfs << "\n```itp\n";
            for(const string& c:save_history) mfs << c << "\n";
            mfs << "```\n";
        }
    }
}

void deserialize_state_bytes(const string& raw,
                             ve& env_stack, vector<HistoryRecord>& history,
                             size_t& cursor, vs& save_history,
                             PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin,
                             bool enforce_theory_match){
    if(raw.size() < 8) throw runtime_error("Invalid state data (too short)");
    BinReader r{raw.data(), raw.size(), 0};
    char magic[4] = {};
    r.r_bytes(magic, 4);
    if(magic[0] != 'Z' || magic[1] != 'F' || magic[2] != 'C' || magic[3] != '1')
        throw runtime_error("Invalid state file magic header");
    uint32_t ver = r.r_u32();
    if(ver != 1 && ver != 2 && ver != 3) throw runtime_error("Unsupported state file version");
    FormalTheory loaded_theory = FormalTheory::ZFC;
    if(ver >= 2){
        uint8_t tb = r.r_u8();
        if(tb > static_cast<uint8_t>(FormalTheory::PA))
            throw runtime_error("Invalid formal theory tag in state file");
        loaded_theory = static_cast<FormalTheory>(tb);
    }
    if(enforce_theory_match && loaded_theory != current_theory){
        throw runtime_error("State file uses " + theory_to_string(loaded_theory) +
                            " theory, but active session uses " + theory_to_string(current_theory));
    }

    // Stage all decoded structures into temporaries before mutating live state.
    u_mss_t tmp_pre_map;
    size_t pm_n = static_cast<size_t>(r.r_u64());
    for(size_t i=0; i<pm_n; ++i){
        string k = r.r_str();
        tmp_pre_map[k] = static_cast<size_t>(r.r_u64());
    }
    vector<pair<size_t, string>> legacy_raw;
    SavedSlice full_globals = read_slice(r, ver, &legacy_raw);

    ve tmp_stack;
    size_t st_n = static_cast<size_t>(r.r_u64());
    tmp_stack.resize(st_n);
    for(size_t i=0; i<st_n; ++i) apply_env_meta(tmp_stack[i], read_env_meta(r));

    vector<HistoryRecord> tmp_hist;
    size_t hn = static_cast<size_t>(r.r_u64());
    tmp_hist.reserve(hn);
    for(size_t i=0; i<hn; ++i) tmp_hist.push_back(read_history_record(r));
    size_t tmp_cursor = static_cast<size_t>(r.r_u64());
    vs tmp_save_hist = r.r_str_vec();

    PermanentRecycleBin tmp_perm;
    tmp_perm.swapped_out_count = static_cast<size_t>(r.r_u64());
    tmp_perm.swap_file_path = r.r_str();
    size_t pn = static_cast<size_t>(r.r_u64());
    for(size_t i=0; i<pn; ++i) tmp_perm.ram_stack.push_back(read_recycle_record(r, ver));

    TempRecycleBin tmp_temp;
    size_t tn = static_cast<size_t>(r.r_u64());
    tmp_temp.stack.reserve(tn);
    for(size_t i=0; i<tn; ++i) tmp_temp.stack.push_back(read_recycle_record(r, ver));

    if(r.pos != r.size) throw runtime_error("Trailing corrupted bytes in state file");

    // Commit cleanly into global tables and context state.
    pre_defined_map = std::move(tmp_pre_map);
    long_names.clear();
    raw_macro_defs.clear();
    symbol_to_rule.clear();
    ast_table.clear();
    rule_to_symbol.clear();
    var_table.clear();
    cr_patterns.clear();
    rule_slot_placeholders.clear();
    symbol_table.clear();
    symbol_map.clear();
    rule_table.clear();
    rule_map.clear();

    current_theory = loaded_theory;
    restore_slice(full_globals);
    for(const auto& [lsid, lraw]:legacy_raw){
        pvs_tvs_t lx = lexer(lraw, symbol_table, false);
        vector<pair<size_t, size_t>> toks;
        toks.reserve(lx.second.size());
        for(size_t i=0; i<lx.second.size(); ++i){
            size_t sp = (i < lx.first.size()) ? lx.first[i] : 0;
            toks.emplace_back(sp, lx.second[i]);
        }
        raw_macro_defs[lsid] = std::move(toks);
    }
    env_stack = std::move(tmp_stack);
    history = std::move(tmp_hist);
    cursor = tmp_cursor;
    save_history = std::move(tmp_save_hist);
    perm_bin = std::move(tmp_perm);
    temp_bin = std::move(tmp_temp);
}

void load_state_file(const string& dir_path, const string& name,
                     ve& env_stack, vector<HistoryRecord>& history,
                     size_t& cursor, vs& save_history,
                     PermanentRecycleBin& perm_bin, TempRecycleBin& temp_bin,
                     bool enforce_theory_match){
    fs::path p = resolve_safe_path(dir_path, name, ".zfcstate");
    if(!fs::exists(p)) throw runtime_error("State file not found: " + p.string());

    std::ifstream ifs(p, std::ios::binary | std::ios::ate);
    if(!ifs) throw runtime_error("Failed to open state file: " + p.string());
    std::streamsize sz = ifs.tellg();
    if(sz < 8) throw runtime_error("Invalid state file (too short)");
    ifs.seekg(0, std::ios::beg);
    string raw(static_cast<size_t>(sz), '\0');
    if(!ifs.read(raw.data(), sz)) throw runtime_error("Failed reading state file: " + p.string());

    deserialize_state_bytes(raw, env_stack, history, cursor, save_history, perm_bin, temp_bin, enforce_theory_match);
}

string encode_base64(const string& raw){
    static const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    string out;
    out.reserve(((raw.size() + 2) / 3) * 4);
    size_t i = 0;
    while(i < raw.size()){
        uint32_t b0 = static_cast<unsigned char>(raw[i++]);
        bool has1 = i < raw.size();
        uint32_t b1 = has1 ? static_cast<unsigned char>(raw[i++]) : 0;
        bool has2 = i < raw.size();
        uint32_t b2 = has2 ? static_cast<unsigned char>(raw[i++]) : 0;
        uint32_t triple = (b0 << 16) | (b1 << 8) | b2;
        out += B64[(triple >> 18) & 0x3F];
        out += B64[(triple >> 12) & 0x3F];
        out += has1 ? B64[(triple >> 6) & 0x3F] : '=';
        out += has2 ? B64[triple & 0x3F] : '=';
    }
    return out;
}

string decode_base64(const string& b64){
    int rev[256];
    std::fill(std::begin(rev), std::end(rev), -1);
    const string alpha = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for(int i=0; i<64; ++i) rev[static_cast<unsigned char>(alpha[static_cast<size_t>(i)])] = i;

    string clean;
    clean.reserve(b64.size());
    for(char c:b64) if(c != ' ' && c != '\t' && c != '\r' && c != '\n') clean += c;
    if(clean.size() % 4 != 0) throw runtime_error("Invalid base64 length in state block");

    string out;
    out.reserve((clean.size() / 4) * 3);
    for(size_t i=0; i<clean.size(); i += 4){
        int c0 = rev[static_cast<unsigned char>(clean[i])];
        int c1 = rev[static_cast<unsigned char>(clean[i + 1])];
        if(c0 < 0 || c1 < 0) throw runtime_error("Invalid base64 character");
        bool p2 = (clean[i + 2] == '='), p3 = (clean[i + 3] == '=');
        int c2 = p2 ? 0 : rev[static_cast<unsigned char>(clean[i + 2])];
        int c3 = p3 ? 0 : rev[static_cast<unsigned char>(clean[i + 3])];
        if(c2 < 0 || c3 < 0) throw runtime_error("Invalid base64 character");
        uint32_t triple = (static_cast<uint32_t>(c0) << 18) | (static_cast<uint32_t>(c1) << 12) |
                          (static_cast<uint32_t>(c2) << 6) | static_cast<uint32_t>(c3);
        out += static_cast<char>((triple >> 16) & 0xFF);
        if(!p2) out += static_cast<char>((triple >> 8) & 0xFF);
        if(!p3) out += static_cast<char>(triple & 0xFF);
    }
    return out;
}

void swap_bottom_to_disk(PermanentRecycleBin& perm_bin, size_t count){
    if(count == 0) throw runtime_error("Swap count must be positive");
    if(count > perm_bin.ram_stack.size())
        throw runtime_error("Requested swap count exceeds RAM recycle bin size");
    if(perm_bin.swap_file_path.empty())
        throw runtime_error("Swap file path is not configured");

    fs::path sp(perm_bin.swap_file_path);
    if(sp.has_parent_path()) fs::create_directories(sp.parent_path());

    std::ofstream ofs(sp, std::ios::binary | std::ios::app);
    if(!ofs) throw runtime_error("Failed to open swap file for append: " + sp.string());

    for(size_t i=0; i<count; ++i){
        BinWriter w;
        write_recycle_record(w, perm_bin.ram_stack[i]);
        unsigned char len_le[8];
        encode_u64_le(static_cast<uint64_t>(w.buf.size()), len_le);
        ofs.write(reinterpret_cast<const char*>(len_le), 8);
        ofs.write(w.buf.data(), static_cast<std::streamsize>(w.buf.size()));
        ofs.write(reinterpret_cast<const char*>(len_le), 8);
        if(!ofs) throw runtime_error("Failed while appending to swap file");
    }
    ofs.flush();

    for(size_t i=0; i<count; ++i) perm_bin.ram_stack.pop_front();
    perm_bin.swapped_out_count += count;
}

void restore_from_disk(PermanentRecycleBin& perm_bin, size_t count){
    if(count == 0) throw runtime_error("Restore count must be positive");
    if(count > perm_bin.swapped_out_count)
        throw runtime_error("Requested restore count exceeds swapped-out record count");
    if(perm_bin.swap_file_path.empty() || !fs::exists(perm_bin.swap_file_path))
        throw runtime_error("Swap file not found: " + perm_bin.swap_file_path);

    std::ifstream ifs(perm_bin.swap_file_path, std::ios::binary);
    if(!ifs) throw runtime_error("Failed to open swap file for restore");

    uint64_t end_pos = static_cast<uint64_t>(fs::file_size(perm_bin.swap_file_path));
    vector<RecycleRecord> restored;
    restored.reserve(count);

    for(size_t i=0; i<count; ++i){
        if(end_pos < 16) throw runtime_error("Corrupted swap file header/footer");
        unsigned char len_le[8];
        ifs.seekg(static_cast<std::streamoff>(end_pos - 8));
        ifs.read(reinterpret_cast<char*>(len_le), 8);
        uint64_t len = decode_u64_le(len_le);
        if(!ifs || len > end_pos - 16)
            throw runtime_error("Invalid record length in swap file");

        uint64_t rec_start = end_pos - 16 - len;
        unsigned char hdr_le[8];
        ifs.seekg(static_cast<std::streamoff>(rec_start));
        ifs.read(reinterpret_cast<char*>(hdr_le), 8);
        uint64_t hdr_len = decode_u64_le(hdr_le);
        if(!ifs || hdr_len != len) throw runtime_error("Mismatched header/footer length in swap file");

        string payload(static_cast<size_t>(len), '\0');
        ifs.read(payload.data(), static_cast<std::streamsize>(len));
        if(!ifs) throw runtime_error("Failed reading swap payload");

        BinReader r{payload.data(), payload.size(), 0};
        RecycleRecord rec = read_recycle_record(r, 3);
        if(r.pos != r.size) throw runtime_error("Corrupt trailing bytes in swap record");
        restored.push_back(std::move(rec));
        end_pos = rec_start;
    }
    ifs.close();

    fs::resize_file(perm_bin.swap_file_path, end_pos);
    // Restored comes out newest-swapped first (R_{k-1}, ..., R_{k-count}); push_front restores exact bottom->top order.
    for(auto& rec:restored) perm_bin.ram_stack.push_front(std::move(rec));
    perm_bin.swapped_out_count -= count;
}
