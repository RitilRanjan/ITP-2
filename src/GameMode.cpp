#include "GameMode.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

static constexpr size_t INVALID_SYM = static_cast<size_t>(-1);

static string trim_ws(const string& s){
    size_t l = 0, r = s.size();
    while(l < r && (s[l] == ' ' || s[l] == '\t' || s[l] == '\r' || s[l] == '\n')) ++l;
    while(r > l && (s[r - 1] == ' ' || s[r - 1] == '\t' || s[r - 1] == '\r' || s[r - 1] == '\n')) --r;
    return s.substr(l, r - l);
}

static string lower_str(string s){
    for(char& c:s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

static string strip_list_prefix(const string& line){
    string s = trim_ws(line);
    if(s.rfind("- ", 0) == 0 || s.rfind("* ", 0) == 0) s = trim_ws(s.substr(2));
    else{
        size_t i = 0;
        while(i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;
        if(i > 0 && i + 1 < s.size() && s[i] == '.' && s[i + 1] == ' ') s = trim_ws(s.substr(i + 2));
    }
    if(s.size() >= 2 && s.front() == '`' && s.back() == '`') s = trim_ws(s.substr(1, s.size() - 2));
    return s;
}

static LevelGoalSpec parse_goal_spec(const string& raw, bool is_formula){
    LevelGoalSpec g;
    g.raw_text = raw;
    g.is_formula = is_formula;

    // Look for ":=" outside double quotes
    bool in_q = false;
    size_t assign_pos = string::npos;
    for(size_t i=0; i + 1 < raw.size(); ++i){
        if(raw[i] == '"') in_q = !in_q;
        else if(!in_q && raw[i] == ':' && raw[i + 1] == '='){ assign_pos = i; break; }
    }
    if(assign_pos == string::npos){
        g.expr_str = trim_ws(raw);
        return g;
    }

    string lhs = trim_ws(raw.substr(0, assign_pos));
    g.expr_str = trim_ws(raw.substr(assign_pos + 2));
    size_t q1 = lhs.find('"');
    if(q1 != string::npos){
        size_t q2 = lhs.find('"', q1 + 1);
        if(q2 == string::npos) throw runtime_error("Unclosed quote in goal specification: " + raw);
        g.required_nick = trim_ws(lhs.substr(0, q1));
        g.required_sig = trim_ws(lhs.substr(q1 + 1, q2 - q1 - 1));
    }else{
        g.required_nick = lhs;
    }
    return g;
}

static bool extract_level_num(const string& name, size_t& out){
    string digits;
    for(char c:name){
        if(std::isdigit(static_cast<unsigned char>(c))) digits += c;
        else if(!digits.empty()) break;
    }
    if(digits.empty()) return false;
    out = static_cast<size_t>(std::stoull(digits));
    return true;
}

static bool parse_nat_index(const string& s, size_t max_val, size_t& out){
    if(s.empty()) return false;
    for(char c:s) if(!std::isdigit(static_cast<unsigned char>(c))) return false;
    try{
        size_t v = static_cast<size_t>(std::stoull(s));
        if(v == 0 || v > max_val) return false;
        out = v;
        return true;
    }catch(...){
        return false;
    }
}

vector<string> list_games(const string& games_dir){
    vector<string> out;
    if(!fs::exists(games_dir)) return out;
    for(const auto& entry:fs::directory_iterator(games_dir)){
        if(!entry.is_directory()) continue;
        string name = entry.path().filename().string();
        if(!name.empty() && name[0] != '.') out.push_back(name);
    }
    auto game_rank = [](const string& g){
        if(g == "basics_of_itp") return 0;
        if(g == "advanced_repl_commands") return 1;
        if(g == "natural_number_game") return 2;
        if(g == "set_theory") return 3;
        return 4;
    };
    std::sort(out.begin(), out.end(), [&](const string& a, const string& b){
        int ra = game_rank(a), rb = game_rank(b);
        if(ra != rb) return ra < rb;
        return a < b;
    });
    return out;
}

GameLevel parse_level_file(const string& file_path, size_t fallback_num){
    std::ifstream ifs(file_path, std::ios::binary);
    if(!ifs) throw runtime_error("Failed to open level file: " + file_path);

    GameLevel lvl;
    lvl.level_num = fallback_num;
    lvl.file_path = file_path;

    enum class Sec{ None, Theory, Init, GoalTerms, GoalFormulas, LockedCmds, AllowedCmds, LockedAxioms, AllowedAxioms, LockedRules, AllowedRules, Hints };
    Sec sec = Sec::None;
    bool has_allowed_cmds = false, has_allowed_axs = false, has_allowed_rules = false;
    unordered_set<string> allowed_cmds, allowed_axs, allowed_rules;
    bool in_fence = false;
    string fence_lang;
    string line;

    auto read_tok_list = [](const string& item, unordered_set<string>& dst){
        string low = lower_str(item);
        if(low == "none" || low == "(none)") return;
        std::istringstream iss(item);
        string tok;
        while(iss >> tok){
            if(!tok.empty() && tok.back() == ',') tok.pop_back();
            if(!tok.empty()) dst.insert(tok);
        }
    };

    while(std::getline(ifs, line)){
        string t = trim_ws(line);
        if(t.empty() || t.rfind("<!--", 0) == 0) continue;

        if(t.rfind("```", 0) == 0){
            if(!in_fence){
                in_fence = true;
                fence_lang = lower_str(trim_ws(t.substr(3)));
            }else{
                in_fence = false;
                fence_lang.clear();
            }
            continue;
        }
        if(in_fence){
            if(sec == Sec::Init){
                if(fence_lang == "zfcstate" || fence_lang == "state") lvl.init_state_b64 += t;
                else lvl.init_commands.push_back(t);
            }
            continue;
        }

        if(t.rfind("# ", 0) == 0){
            lvl.title = trim_ws(t.substr(2));
            size_t parsed_num = 0;
            if(extract_level_num(lvl.title, parsed_num)) lvl.level_num = parsed_num;
            continue;
        }
        if(t.rfind("## ", 0) == 0){
            string raw_h = trim_ws(t.substr(3));
            string h = lower_str(raw_h);
            if(h.find("theory") != string::npos){
                size_t col = raw_h.find(':');
                if(col != string::npos){
                    string rhs = trim_ws(raw_h.substr(col + 1));
                    if(!rhs.empty()) lvl.theory = parse_theory(rhs);
                }
                sec = Sec::Theory;
            }
            else if(h.find("initial") != string::npos) sec = Sec::Init;
            else if(h.find("goal term") != string::npos) sec = Sec::GoalTerms;
            else if(h.find("goal formula") != string::npos) sec = Sec::GoalFormulas;
            else if(h.find("locked axiom") != string::npos) sec = Sec::LockedAxioms;
            else if(h.find("allowed axiom") != string::npos){ sec = Sec::AllowedAxioms; has_allowed_axs = true; }
            else if(h.find("locked rule") != string::npos || h.find("locked inference") != string::npos) sec = Sec::LockedRules;
            else if(h.find("allowed rule") != string::npos || h.find("allowed inference") != string::npos){ sec = Sec::AllowedRules; has_allowed_rules = true; }
            else if(h.find("allowed command") != string::npos){ sec = Sec::AllowedCmds; has_allowed_cmds = true; }
            else if(h.find("locked") != string::npos) sec = Sec::LockedCmds;
            else if(h.find("walkthrough") != string::npos) sec = Sec::None;
            else if(h.find("hint") != string::npos) sec = Sec::Hints;
            else sec = Sec::None;
            continue;
        }

        string item = strip_list_prefix(t);
        if(item.empty()) continue;

        if(sec == Sec::Theory){
            lvl.theory = parse_theory(item);
        }else if(sec == Sec::Init){
            lvl.init_commands.push_back(item);
        }else if(sec == Sec::GoalTerms){
            if(lower_str(item) != "none" && lower_str(item) != "(none)")
                lvl.goal_terms.push_back(parse_goal_spec(item, false));
        }else if(sec == Sec::GoalFormulas){
            if(lower_str(item) != "none" && lower_str(item) != "(none)")
                lvl.goal_formulas.push_back(parse_goal_spec(item, true));
        }else if(sec == Sec::LockedCmds){
            read_tok_list(item, lvl.locked_commands);
        }else if(sec == Sec::AllowedCmds){
            read_tok_list(item, allowed_cmds);
        }else if(sec == Sec::LockedAxioms){
            read_tok_list(item, lvl.locked_axioms);
        }else if(sec == Sec::AllowedAxioms){
            read_tok_list(item, allowed_axs);
        }else if(sec == Sec::LockedRules){
            read_tok_list(item, lvl.locked_rules);
        }else if(sec == Sec::AllowedRules){
            read_tok_list(item, allowed_rules);
        }else if(sec == Sec::Hints){
            lvl.hints.push_back(item);
        }
    }

    if(has_allowed_cmds){
        static const vector<string> lockable_cmds = {
            "cv","cpv","cpt","cpu","cpf","cdv","cdt","cdu","cdf","cR",
            "def_f","def_r","ua","ir","apply","apply2","apply3","epsilon","iota",
            "fold","is","st","cb","ca","cnf","dnf","auto","search",
            "simp_l","simp_r","mission","contra","intro","neg+","neg-",
            "and","or","split","iff","left","right","imply","df","do","priority"
        };
        for(const string& c:lockable_cmds){
            if(!allowed_cmds.count(c)) lvl.locked_commands.insert(c);
        }
    }
    if(has_allowed_axs){
        vector<string> all_axs = {"E1","E2","E3","Q1","Q2"};
        if(lvl.theory == FormalTheory::ZFC){
            for(const char* a:{"extension","regularity","specification","pairing","union","power","infinity","replacement","choice"})
                all_axs.emplace_back(a);
        }else if(lvl.theory == FormalTheory::PA){
            for(const char* a:{"PA1","PA2","PA_ind"})
                all_axs.emplace_back(a);
        }
        for(const string& a:all_axs){
            if(!allowed_axs.count(a)) lvl.locked_axioms.insert(a);
        }
    }
    if(has_allowed_rules){
        if(allowed_rules.count("PC") || allowed_rules.count("PC1")){
            allowed_rules.insert("PC");
            allowed_rules.insert("PC1");
        }
        static const vector<string> all_rls = {"QR1","QR2","PC","PC1","PC2"};
        for(const string& r:all_rls){
            if(!allowed_rules.count(r)) lvl.locked_rules.insert(r);
        }
    }
    if(lvl.locked_rules.count("PC") || lvl.locked_rules.count("PC1")){
        lvl.locked_rules.insert("PC");
        lvl.locked_rules.insert("PC1");
    }

    if(lvl.title.empty()) lvl.title = "Level " + std::to_string(lvl.level_num);
    return lvl;
}

vector<GameLevel> load_game_levels(const string& games_dir, const string& game_name){
    fs::path gdir = fs::path(games_dir) / game_name;
    if(!fs::exists(gdir) || !fs::is_directory(gdir))
        throw runtime_error("Game folder not found: " + gdir.string());

    vector<pair<size_t, fs::path>> files;
    size_t seq = 1;
    for(const auto& entry:fs::directory_iterator(gdir)){
        if(!entry.is_regular_file()) continue;
        string fn = entry.path().filename().string();
        if(fn.empty() || fn[0] == '.') continue;
        if(entry.path().extension() != ".md") continue;
        size_t num = seq++;
        extract_level_num(entry.path().stem().string(), num);
        files.emplace_back(num, entry.path());
    }
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b){
        if(a.first != b.first) return a.first < b.first;
        return a.second.filename().string() < b.second.filename().string();
    });

    vector<GameLevel> out;
    out.reserve(files.size());
    for(size_t i=0; i<files.size(); ++i){
        GameLevel lvl = parse_level_file(files[i].second.string(), i + 1);
        lvl.level_num = i + 1;
        out.push_back(std::move(lvl));
    }
    return out;
}

static void reset_kernel_globals(FormalTheory theory = FormalTheory::ZFC){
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
    pre_defined_map.clear();
    rule_table.clear();
    rule_map.clear();
    precompute(theory);
}

void setup_game_level(command_context& ctx, const GameLevel& lvl, bool print_intro){
    ctx.game = game_runtime_state{};
    if(!lvl.init_state_b64.empty()){
        string raw = decode_base64(lvl.init_state_b64);
        deserialize_state_bytes(raw, ctx.env_stack, ctx.undo_history, ctx.history_cursor,
                                ctx.save_history, ctx.perm_bin, ctx.temp_bin);
    }else{
        reset_kernel_globals(lvl.theory);
        init_root_env(ctx.env_stack);
        ctx.command_history.clear();
        ctx.undo_history.clear();
        ctx.history_cursor = 0;
        ctx.save_history.clear();
        ctx.perm_bin.clear();
        ctx.temp_bin.clear();

        std::ostringstream sink;
        ostream* prev_out = ctx.out;
        ctx.out = &sink;
        try{
            for(const string& cmd:lvl.init_commands) execute_command(ctx, cmd);
        }catch(...){
            ctx.out = prev_out;
            throw;
        }
        ctx.out = prev_out;
    }

    // Reset player undo/history baseline cleanly after initial state setup.
    ctx.command_history.clear();
    ctx.undo_history.clear();
    ctx.history_cursor = 0;
    ctx.save_history.clear();
    ctx.perm_bin.clear();
    ctx.temp_bin.clear();

    ctx.game.active = true;
    ctx.game.locked_commands = lvl.locked_commands;
    ctx.game.locked_axioms = lvl.locked_axioms;
    ctx.game.locked_rules = lvl.locked_rules;
    ctx.game.hints = lvl.hints;
    ctx.game.next_hint_idx = 0;

    if(!print_intro) return;

    auto paint = [&](const string& code, const string& s){
        return ctx.use_color ? (code + s + "\033[0m") : s;
    };
    const string C_HDR  = "\033[1;36m"; // bold cyan
    const string C_GOAL = "\033[1;34m"; // bold blue
    const string C_ITEM = "\033[36m";   // cyan

    *ctx.out << "\n" << paint(C_HDR, "=== " + lvl.title + " ===") << "\n";
    if(!lvl.goal_terms.empty()){
        *ctx.out << paint(C_GOAL, "Goal Term(s) to create:") << "\n";
        for(const auto& gt:lvl.goal_terms) *ctx.out << "  - " << paint(C_ITEM, gt.raw_text) << "\n";
    }
    if(!lvl.goal_formulas.empty()){
        *ctx.out << paint(C_GOAL, "Goal Formula(s) to create & prove:") << "\n";
        for(const auto& gf:lvl.goal_formulas) *ctx.out << "  - " << paint(C_ITEM, gf.raw_text) << "\n";
    }
    *ctx.out << "\n" << paint(C_HDR, "Initial Program State:") << "\n";
    execute_command(ctx, "state");
    if(!lvl.hints.empty()) execute_command(ctx, "hint");
    *ctx.out << "\n";
}

static const node* unwrap_p_root(const node* n){
    auto pit = pre_defined_map.find("P");
    if(pit == pre_defined_map.end()) return n;
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == pit->second)
            n = in->children[0].get();
        else break;
    }
    return n;
}

static u_pn try_parse_expr(const string& expr, const string& start_nt){
    try{
        auto [sp, toks] = lexer(expr, symbol_table, false);
        if(toks.empty()) return nullptr;
        return parse_tokens(toks, sp, pre_defined_map.at(start_nt));
    }catch(...){
        return nullptr;
    }
}

static bool signature_matches(size_t sym_id, const string& req_sig){
    if(req_sig.empty()) return true;
    vps_ts want_parts = split(req_sig);
    vs want;
    for(const auto& p:want_parts) want.push_back(p.second);

    if(auto lit = long_names.find(sym_id); lit != long_names.end()) return lit->second == want;
    if(auto srit = symbol_to_rule.find(sym_id); srit != symbol_to_rule.end()){
        size_t rid = srit->second;
        const production_rule& pr = rule_table[rid]->first;
        const vs_t& slots = rule_slot_placeholders.count(rid) ? rule_slot_placeholders.at(rid) : vs_t{};
        vs have;
        for(size_t i=0; i<pr.RHS.size(); ++i){
            size_t sym = (i < slots.size() && slots[i] != INVALID_SYM) ? slots[i] : pr.RHS[i];
            have.push_back(symbol_table[sym].name);
        }
        return have == want;
    }
    return want.size() == 1 && want[0] == symbol_table[sym_id].name;
}

static bool symbol_matches_goal_ast(size_t sym_id, const LevelGoalSpec& spec, const node* goal_ast){
    if(!spec.required_nick.empty() && symbol_table[sym_id].name != spec.required_nick) return false;
    if(!signature_matches(sym_id, spec.required_sig)) return false;

    if(spec.expr_str.empty()){
        // Definition-free schema or named symbol goal.
        return symbol_to_rule.count(sym_id) > 0 || ast_table.count(sym_id) > 0;
    }

    auto ait = ast_table.find(sym_id);
    if(ait != ast_table.end() && ait->second && goal_ast){
        return ast_equals(unwrap_p_root(ait->second.get()), unwrap_p_root(goal_ast), true);
    }
    if(auto rit = raw_macro_defs.find(sym_id); rit != raw_macro_defs.end()){
        vps_ts b = split(spec.expr_str);
        if(rit->second.size() != b.size()) return false;
        for(size_t i=0; i<b.size(); ++i){
            size_t sid = rit->second[i].second;
            if(sid >= symbol_table.size() || symbol_table[sid].name != b[i].second) return false;
        }
        return true;
    }
    return false;
}

static bool match_goal_term(const LevelGoalSpec& gt){
    u_pn parsed_t = gt.expr_str.empty() ? nullptr : try_parse_expr(gt.expr_str, "T");
    if(!gt.expr_str.empty() && !parsed_t) parsed_t = try_parse_expr(gt.expr_str, "U");

    for(size_t sid = 6; sid < symbol_table.size(); ++sid){
        if(symbol_table[sid].name.empty()) continue;
        stype st = symbol_table[sid].type;
        if(!is_function_like(st) && st != stype::c) continue;
        if(gt.required_nick.empty() && gt.required_sig.empty() && gt.expr_str == symbol_table[sid].name)
            return true;
        if(symbol_matches_goal_ast(sid, gt, parsed_t.get())) return true;
    }
    return false;
}

static bool match_goal_formula(const LevelGoalSpec& gf, const environment& root_env){
    u_pn parsed_f = gf.expr_str.empty() ? nullptr : try_parse_expr(gf.expr_str, "F");
    for(size_t fid:root_env.proven){
        if(gf.required_nick.empty() && gf.required_sig.empty() && gf.expr_str == symbol_table[fid].name)
            return true;
        if(symbol_matches_goal_ast(fid, gf, parsed_f.get())) return true;
    }
    return false;
}

bool is_level_cleared(const GameLevel& lvl, const command_context& ctx){
    if(lvl.goal_terms.empty() && lvl.goal_formulas.empty()) return false;
    if(ctx.env_stack.empty()) return false;

    for(const auto& gt:lvl.goal_terms){
        if(!match_goal_term(gt)) return false;
    }
    const environment& root_env = ctx.env_stack[0];
    for(const auto& gf:lvl.goal_formulas){
        if(!match_goal_formula(gf, root_env)) return false;
    }
    return true;
}

static string gm_col(bool use_color, const string& code, const string& s){
    return use_color ? (code + s + "\033[0m") : s;
}

static bool play_level_loop(std::istream& in, std::ostream& out, const vector<GameLevel>& levels, size_t start_idx){
    bool use_color = (&out == &std::cout);
    size_t idx = start_idx;
    while(idx < levels.size()){
        command_context ctx;
        ctx.out = &out;
        ctx.use_color = use_color;
        setup_game_level(ctx, levels[idx], true);

        if(is_level_cleared(levels[idx], ctx)){
            out << gm_col(use_color, "\033[1;32m", "congratulations! level cleared") << "\n";
        }else{
            string line;
            while(true){
                out << gm_col(use_color, "\033[1;33m", "[env:" + std::to_string(ctx.env_stack.size() - 1));
                if(ctx.env_stack.size() > 1 && ctx.env_stack.back().target != INVALID_SYM)
                    out << " " << gm_col(use_color, "\033[1;35m", "goal:" + symbol_table[ctx.env_stack.back().target].name);
                out << gm_col(use_color, "\033[1;33m", "]") << gm_col(use_color, "\033[1;36m", "> ") << std::flush;
                if(!std::getline(in, line)) return false;

                bool keep = true;
                try{
                    keep = execute_command(ctx, line);
                }catch(const std::exception& e){
                    out << gm_col(use_color, "\033[1;31m", string("Error: ") + e.what()) << "\n";
                    continue;
                }
                if(!keep) return true;// exited root env -> back to level menu

                if(is_level_cleared(levels[idx], ctx)){
                    out << gm_col(use_color, "\033[1;32m", "congratulations! level cleared") << "\n";
                    break;
                }
            }
        }

        // Level cleared: 2 options (next level vs back to level menu)
        while(true){
            out << gm_col(use_color, "\033[1;36m", "Options:") << "\n"
                << "  " << gm_col(use_color, "\033[1;33m", "1.") << " " << gm_col(use_color, "\033[94m", "Go to next level") << "\n"
                << "  " << gm_col(use_color, "\033[1;33m", "2.") << " " << gm_col(use_color, "\033[94m", "Back to level menu") << "\n"
                << gm_col(use_color, "\033[1;94m", "Enter choice (1/2): ") << std::flush;
            string ch;
            if(!std::getline(in, ch)) return false;
            ch = lower_str(trim_ws(ch));
            if(ch == "1" || ch == "next"){
                if(idx + 1 < levels.size()){
                    ++idx;
                    break;
                }
                out << gm_col(use_color, "\033[1;32m", "All levels in this game are cleared! Returning to level menu.") << "\n";
                return true;
            }
            if(ch == "2" || ch == "menu" || ch == "level" || ch == "exit") return true;
            out << gm_col(use_color, "\033[1;31m", "Please enter 1 or 2.") << "\n";
        }
    }
    return true;
}

static string strip_level_display_prefix(const string& title){
    string low = lower_str(title);
    if(low.rfind("level ", 0) == 0){
        size_t i = 6;
        while(i < title.size() && std::isdigit(static_cast<unsigned char>(title[i]))) ++i;
        if(i > 6){
            if(i < title.size() && (title[i] == ':' || title[i] == '-')) ++i;
            while(i < title.size() && std::isspace(static_cast<unsigned char>(title[i]))) ++i;
            if(i < title.size()) return title.substr(i);
        }
    }
    return title;
}

static bool run_level_menu(std::istream& in, std::ostream& out, const string& games_dir, const string& game_name){
    bool use_color = (&out == &std::cout);
    vector<GameLevel> levels = load_game_levels(games_dir, game_name);
    if(levels.empty()){
        out << gm_col(use_color, "\033[33m", "No levels found in game '" + game_name + "'. Returning to game menu.") << "\n";
        return true;
    }

    while(true){
        out << "\n" << gm_col(use_color, "\033[1;36m", "Game '")
            << gm_col(use_color, "\033[1;35m", game_name)
            << gm_col(use_color, "\033[1;36m", "' has " + std::to_string(levels.size()) + " level(s):") << "\n";
        for(size_t i=0; i<levels.size(); ++i){
            out << "  " << gm_col(use_color, "\033[1;33m", std::to_string(i + 1) + ".")
                << " " << gm_col(use_color, "\033[36m", strip_level_display_prefix(levels[i].title)) << "\n";
        }
        out << gm_col(use_color, "\033[1;94m", "Enter level number (1-" + std::to_string(levels.size()) + ") or 'exit' for game menu: ") << std::flush;

        string choice;
        if(!std::getline(in, choice)) return false;
        choice = trim_ws(choice);
        if(lower_str(choice) == "exit") return true;

        size_t lvl_num = 0;
        if(!parse_nat_index(choice, levels.size(), lvl_num)){
            out << gm_col(use_color, "\033[1;31m", "Invalid level number. Please enter 1.." + std::to_string(levels.size()) + " or 'exit'.") << "\n";
            continue;
        }
        if(!play_level_loop(in, out, levels, lvl_num - 1)) return false;
    }
}

static void run_game_menu(std::istream& in, std::ostream& out, const string& games_dir){
    bool use_color = (&out == &std::cout);
    while(true){
        vector<string> games = list_games(games_dir);
        if(games.empty()){
            out << gm_col(use_color, "\033[1;31m", "No games found in '" + games_dir + "'. Exiting.") << "\n";
            return;
        }
        out << "\n" << gm_col(use_color, "\033[1;36m", "Available Games:") << "\n";
        for(size_t i=0; i<games.size(); ++i){
            out << "  " << gm_col(use_color, "\033[1;33m", std::to_string(i + 1) + ".")
                << " " << gm_col(use_color, "\033[1;35m", games[i]) << "\n";
        }
        out << gm_col(use_color, "\033[1;94m", "Enter game name or serial number (or 'exit' to quit): ") << std::flush;

        string choice;
        if(!std::getline(in, choice)) return;
        choice = trim_ws(choice);
        if(lower_str(choice) == "exit") return;

        string picked;
        size_t serial = 0;
        if(parse_nat_index(choice, games.size(), serial)){
            picked = games[serial - 1];
        }else{
            for(const string& g:games){
                if(g == choice){ picked = g; break; }
            }
        }
        if(picked.empty()){
            out << gm_col(use_color, "\033[1;31m", "Invalid game selection.") << "\n";
            continue;
        }
        if(!run_level_menu(in, out, games_dir, picked)) return;
    }
}

void run_app(std::istream& in, std::ostream& out, const string& games_dir){
    bool use_color = (&out == &std::cout);
    while(true){
        out << gm_col(use_color, "\033[1;36m", "Select mode:") << "\n"
            << "  " << gm_col(use_color, "\033[1;33m", "1.") << " " << gm_col(use_color, "\033[1;35m", "Creative Mode") << "\n"
            << "  " << gm_col(use_color, "\033[1;33m", "2.") << " " << gm_col(use_color, "\033[1;35m", "Game Mode") << "\n"
            << gm_col(use_color, "\033[1;94m", "Enter choice (creative/game or 'exit'): ") << std::flush;
        string mode;
        if(!std::getline(in, mode)) return;
        mode = lower_str(trim_ws(mode));
        if(mode.empty()) continue;
        if(mode == "exit") return;
        if(mode == "1" || mode == "creative" || mode == "c"){
            FormalTheory picked_theory = FormalTheory::ZFC;
            while(true){
                out << "\n" << gm_col(use_color, "\033[1;36m", "Select formal theory:") << "\n"
                    << "  " << gm_col(use_color, "\033[1;33m", "1.") << " " << gm_col(use_color, "\033[1;35m", "FOL") << " " << gm_col(use_color, "\033[36m", "(First-Order Logic)") << "\n"
                    << "  " << gm_col(use_color, "\033[1;33m", "2.") << " " << gm_col(use_color, "\033[1;35m", "ZFC") << " " << gm_col(use_color, "\033[36m", "(Zermelo-Fraenkel Set Theory with Choice)") << "\n"
                    << "  " << gm_col(use_color, "\033[1;33m", "3.") << " " << gm_col(use_color, "\033[1;35m", "PA")  << " " << gm_col(use_color, "\033[36m", "(Peano Arithmetic)") << "\n"
                    << gm_col(use_color, "\033[1;94m", "Enter choice (fol/zfc/pa or 'exit'): ") << std::flush;
                string th;
                if(!std::getline(in, th)) return;
                string tl = lower_str(trim_ws(th));
                if(tl.empty()) continue;
                if(tl == "exit") return;
                if(tl == "1" || tl == "fol"){ picked_theory = FormalTheory::FOL; break; }
                if(tl == "2" || tl == "zfc"){ picked_theory = FormalTheory::ZFC; break; }
                if(tl == "3" || tl == "pa"){ picked_theory = FormalTheory::PA; break; }
                out << gm_col(use_color, "\033[1;31m", "Invalid choice. Enter 1 (fol), 2 (zfc), 3 (pa), or 'exit'.") << "\n";
            }
            reset_kernel_globals(picked_theory);
            command_context ctx;
            ctx.out = &out;
            ctx.use_color = use_color;
            init_root_env(ctx.env_stack);
            out << gm_col(use_color, "\033[1;32m", "Antigravity ITP REPL - Creative Mode [" + theory_to_string(picked_theory) + "]")
                << " " << gm_col(use_color, "\033[94m", "(type 'help' or 'exit')") << "\n";
            run_repl(ctx, in);
            return;
        }
        if(mode == "2" || mode == "game" || mode == "g"){
            run_game_menu(in, out, games_dir);
            return;
        }
        out << gm_col(use_color, "\033[1;31m", "Invalid choice. Enter 1 (creative), 2 (game), or 'exit'.") << "\n";
    }
}
