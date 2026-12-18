#include "GameMode.h"
#include <emscripten/bind.h>
#include <emscripten/emscripten.h>
#include <algorithm>
#include <cstdlib>
#include <sstream>

using namespace emscripten;

namespace{

static string js_prompt_str(const string& msg, const string& def_val = ""){
    char* res = reinterpret_cast<char*>(EM_ASM_PTR({
        const m = UTF8ToString($0);
        const d = UTF8ToString($1);
        const ans = window.prompt(m, d);
        if(ans === null) return 0;
        const len = lengthBytesUTF8(ans) + 1;
        const ptr = _malloc(len);
        stringToUTF8(ans, ptr, len);
        return ptr;
    }, msg.c_str(), def_val.c_str()));
    if(!res) throw runtime_error("Prompt cancelled by user");
    string out(res);
    std::free(res);
    return out;
}

static bool js_confirm_bool(const string& msg){
    int ok = EM_ASM_INT({
        return window.confirm(UTF8ToString($0)) ? 1 : 0;
    }, msg.c_str());
    return ok != 0;
}

struct WasmExpandPromptHandler: public expand_prompt_handler{
    string request_placeholder_input(size_t ph_id) override{
        string pname = (ph_id < symbol_table.size()) ? symbol_table[ph_id].name : "?";
        return js_prompt_str("Enter nickname/expression for placeholder '" + pname + "':");
    }
    bool confirm_variable_capture(const string& message) override{
        return js_confirm_bool(message + "\nProceed anyway?");
    }
};

struct WasmIoPromptHandler: public io_prompt_handler{
    string request_filename(const string& prompt) override{
        return js_prompt_str(prompt);
    }
    bool request_confirmation(const string& prompt) override{
        return js_confirm_bool(prompt);
    }
};

static float wasm_priority_prompter(const string& rule_desc, float used_prio){
    string s = js_prompt_str(
        "Priority clash on rule (" + rule_desc + ") at priority " + std::to_string(used_prio) +
        ". Enter a new floating-point priority:",
        "1.0"
    );
    return std::stof(s);
}

static command_context g_ctx;
static std::ostringstream g_out;
static WasmExpandPromptHandler g_expand_prompt;
static WasmIoPromptHandler g_io_prompt;
static bool g_has_level = false;
static GameLevel g_active_level;

static void reset_globals_and_ctx(FormalTheory th){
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

    precompute(th);

    g_ctx = command_context();
    init_root_env(g_ctx.env_stack);
    g_ctx.use_color = false;
    g_ctx.out = &g_out;
    g_ctx.prompt_handler = &g_expand_prompt;
    g_ctx.io_handler = &g_io_prompt;
    g_ctx.priority_prompter = wasm_priority_prompter;
    g_has_level = false;
}

static string json_escape(const string& s){
    string out = "\"";
    for(unsigned char c:s){
        if(c == '"') out += "\\\"";
        else if(c == '\\') out += "\\\\";
        else if(c == '\n') out += "\\n";
        else if(c == '\r') out += "\\r";
        else if(c == '\t') out += "\\t";
        else if(c < 0x20){
            char buf[8];
            std::snprintf(buf, sizeof(buf), "\\u%04x", c);
            out += buf;
        }else out.push_back(static_cast<char>(c));
    }
    out.push_back('"');
    return out;
}

static string json_str_array(const vs& v){
    string out = "[";
    for(size_t i=0; i<v.size(); ++i){
        if(i > 0) out += ",";
        out += json_escape(v[i]);
    }
    out += "]";
    return out;
}

static string stype_label(stype t, bool is_long, bool is_assumed){
    if(t == stype::nv) return is_assumed ? "Assumed Variable" : "Variable";
    if(t == stype::c) return "Constant";
    if(t == stype::pv) return "Placeholder Var";
    if(t == stype::pt) return "Placeholder Term";
    if(t == stype::pu) return "Placeholder Non-Var";
    if(t == stype::pf) return "Placeholder Formula";
    if(t == stype::dv) return "Distinct Var";
    if(t == stype::dt) return "Distinct Term";
    if(t == stype::du) return "Distinct Non-Var";
    if(t == stype::df) return "Distinct Formula";
    if(t == stype::R)  return "Repetition";
    if(t == stype::fm) return is_long ? "Long Func Macro" : "Short Func Macro";
    if(t == stype::tm) return is_long ? "Long Term" : "Term";
    if(t == stype::fs) return is_long ? "Long Func Schema" : "Func Schema";
    if(t == stype::ts) return is_long ? "Long Term Schema" : "Term Schema";
    if(t == stype::rm) return is_long ? "Long Rel Macro" : "Short Rel Macro";
    if(t == stype::fo) return is_long ? "Long Formula" : "Formula";
    if(t == stype::rs) return is_long ? "Long Rel Schema" : "Rel Schema";
    if(t == stype::fos) return is_long ? "Long Formula Schema" : "Formula Schema";
    return "Other";
}

static string build_state_json_inner(){
    std::ostringstream j;
    j << "{";
    j << "\"theory\":" << json_escape(theory_to_string(current_theory)) << ",";
    j << "\"game_active\":" << (g_ctx.game.active ? "true" : "false") << ",";
    j << "\"cleared\":" << ((g_has_level && is_level_cleared(g_active_level, g_ctx)) ? "true" : "false") << ",";
    j << "\"can_undo\":" << (g_ctx.history_cursor > 0 ? "true" : "false") << ",";
    j << "\"can_redo\":" << (g_ctx.history_cursor < g_ctx.undo_history.size() ? "true" : "false") << ",";
    j << "\"command_count\":" << g_ctx.save_history.size() << ",";

    j << "\"env_stack\":[";
    for(size_t ei=0; ei<g_ctx.env_stack.size(); ++ei){
        if(ei > 0) j << ",";
        const environment& env = g_ctx.env_stack[ei];
        size_t s0 = env.symbol_start;
        size_t s1 = (ei + 1 < g_ctx.env_stack.size()) ? g_ctx.env_stack[ei + 1].symbol_start : symbol_table.size();

        j << "{";
        j << "\"index\":" << ei << ",";
        string tgt = (env.target < symbol_table.size() && !symbol_table[env.target].name.empty())
                     ? symbol_table[env.target].name : "";
        string tgt_def = (env.target < symbol_table.size() && ast_table.count(env.target) && ast_table[env.target])
                         ? pretty_print_colored(ast_table[env.target].get(), false) : "";
        j << "\"target\":" << json_escape(tgt) << ",";
        j << "\"target_def\":" << json_escape(tgt_def) << ",";

        vs proven_names;
        for(size_t pid:env.proven){
            if(pid < symbol_table.size() && !symbol_table[pid].name.empty())
                proven_names.push_back(symbol_table[pid].name);
        }
        std::sort(proven_names.begin(), proven_names.end());
        j << "\"proven\":" << json_str_array(proven_names) << ",";

        j << "\"objects\":[";
        bool first_obj = true;
        for(size_t sid = s0; sid < s1; ++sid){
            const symbol& sym = symbol_table[sid];
            if(sym.name.empty() || sym.type == stype::on || sym.type == stype::ot) continue;
            if(!first_obj) j << ",";
            first_obj = false;

            bool is_l = long_names.count(sid) > 0;
            bool is_ass = env.assumed_vars.count(sid) > 0;
            string sig_str;
            if(is_l){
                for(size_t k=0; k<long_names[sid].size(); ++k){
                    if(k > 0) sig_str += " ";
                    sig_str += long_names[sid][k];
                }
            }else if(symbol_to_rule.count(sid)){
                size_t rid = symbol_to_rule[sid];
                if(rid < rule_table.size() && rule_table[rid] != rule_map.end()){
                    const vs_t& rhs = rule_table[rid]->first.RHS;
                    auto sit = rule_slot_placeholders.find(rid);
                    for(size_t k=0; k<rhs.size(); ++k){
                        if(k > 0) sig_str += " ";
                        if(sit != rule_slot_placeholders.end() && k < sit->second.size() &&
                           sit->second[k] < symbol_table.size() && !symbol_table[sit->second[k]].name.empty()){
                            sig_str += symbol_table[sit->second[k]].name;
                        }else if(rhs[k] < symbol_table.size()){
                            sig_str += symbol_table[rhs[k]].name;
                        }
                    }
                }
            }

            string def_str;
            if(auto ait = ast_table.find(sid); ait != ast_table.end() && ait->second){
                def_str = pretty_print_colored(ait->second.get(), false);
            }else if(auto rmit = raw_macro_defs.find(sid); rmit != raw_macro_defs.end()){
                def_str = format_lexed_tokens(rmit->second);
            }else if(auto cit = cr_patterns.find(sid); cit != cr_patterns.end()){
                for(size_t k=0; k<cit->second.size(); ++k){
                    if(k > 0) def_str += " ";
                    size_t cid = cit->second[k].second;
                    if(cid < symbol_table.size()) def_str += symbol_table[cid].name;
                }
            }

            j << "{";
            j << "\"name\":" << json_escape(sym.name) << ",";
            j << "\"kind\":" << json_escape(stype_label(sym.type, is_l, is_ass)) << ",";
            j << "\"is_formula\":" << (is_formula_or_formula_schema(sid) ? "true" : "false") << ",";
            j << "\"is_proven\":" << (is_proven_anywhere(g_ctx.env_stack, sid) ? "true" : "false") << ",";
            j << "\"signature\":" << json_escape(sig_str) << ",";
            j << "\"definition\":" << json_escape(def_str);
            j << "}";
        }
        j << "]";
        j << "}";
    }
    j << "]";
    j << "}";
    return j.str();
}

} // namespace

string wasm_init_creative(const string& theory_name){
    try{
        reset_globals_and_ctx(parse_theory(theory_name));
        return "{\"ok\":true,\"state\":" + build_state_json_inner() + "}";
    }catch(const std::exception& e){
        return "{\"ok\":false,\"error\":" + json_escape(e.what()) + "}";
    }
}

string wasm_get_games_catalog(){
    try{
        vs games = list_games("/games");
        std::ostringstream j;
        j << "[";
        for(size_t gi=0; gi<games.size(); ++gi){
            if(gi > 0) j << ",";
            auto lvls = load_game_levels("/games", games[gi]);
            j << "{\"id\":" << json_escape(games[gi]) << ",\"levels\":[";
            for(size_t li=0; li<lvls.size(); ++li){
                if(li > 0) j << ",";
                j << "{\"num\":" << (li + 1) << ",\"title\":" << json_escape(lvls[li].title)
                  << ",\"theory\":" << json_escape(theory_to_string(lvls[li].theory)) << "}";
            }
            j << "]}";
        }
        j << "]";
        return j.str();
    }catch(const std::exception& e){
        return "{\"error\":" + json_escape(e.what()) + "}";
    }
}

string wasm_load_game_level(const string& game_name, size_t level_idx){
    try{
        auto lvls = load_game_levels("/games", game_name);
        if(level_idx == 0 || level_idx > lvls.size())
            throw runtime_error("Level index out of range");

        g_out.str(""); g_out.clear();
        g_active_level = lvls[level_idx - 1];
        g_has_level = true;

        g_ctx = command_context();
        g_ctx.use_color = false;
        g_ctx.out = &g_out;
        g_ctx.prompt_handler = &g_expand_prompt;
        g_ctx.io_handler = &g_io_prompt;
        g_ctx.priority_prompter = wasm_priority_prompter;

        setup_game_level(g_ctx, g_active_level, false);
        g_ctx.use_color = false;
        g_ctx.out = &g_out;
        g_ctx.prompt_handler = &g_expand_prompt;
        g_ctx.io_handler = &g_io_prompt;
        g_ctx.priority_prompter = wasm_priority_prompter;

        vs g_terms, g_forms;
        for(const auto& gt:g_active_level.goal_terms) g_terms.push_back(gt.raw_text);
        for(const auto& gf:g_active_level.goal_formulas) g_forms.push_back(gf.raw_text);

        std::ostringstream j;
        j << "{";
        j << "\"ok\":true,";
        j << "\"game\":" << json_escape(game_name) << ",";
        j << "\"level_num\":" << level_idx << ",";
        j << "\"total_levels\":" << lvls.size() << ",";
        j << "\"title\":" << json_escape(g_active_level.title) << ",";
        j << "\"theory\":" << json_escape(theory_to_string(g_active_level.theory)) << ",";
        j << "\"goal_terms\":" << json_str_array(g_terms) << ",";
        j << "\"goal_formulas\":" << json_str_array(g_forms) << ",";
        j << "\"hints\":" << json_str_array(g_active_level.hints) << ",";
        j << "\"state\":" << build_state_json_inner();
        j << "}";
        return j.str();
    }catch(const std::exception& e){
        return "{\"ok\":false,\"error\":" + json_escape(e.what()) + "}";
    }
}

string wasm_run_cmd(const string& line){
    g_out.str(""); g_out.clear();
    try{
        bool keep = execute_command(g_ctx, line);
        return "{\"ok\":true,\"keep_running\":" + string(keep ? "true" : "false") +
               ",\"output\":" + json_escape(g_out.str()) +
               ",\"state\":" + build_state_json_inner() + "}";
    }catch(const std::exception& e){
        return "{\"ok\":false,\"output\":" + json_escape(g_out.str()) +
               ",\"error\":" + json_escape(e.what()) +
               ",\"state\":" + build_state_json_inner() + "}";
    }
}

string wasm_get_state(){
    return build_state_json_inner();
}

string wasm_export_state_b64(){
    try{
        string raw = serialize_state_bytes(g_ctx.env_stack, g_ctx.undo_history, g_ctx.history_cursor,
                                           g_ctx.save_history, g_ctx.perm_bin, g_ctx.temp_bin);
        return "{\"ok\":true,\"b64\":" + json_escape(encode_base64(raw)) + "}";
    }catch(const std::exception& e){
        return "{\"ok\":false,\"error\":" + json_escape(e.what()) + "}";
    }
}

string wasm_import_state_b64(const string& b64){
    try{
        string raw = decode_base64(b64);
        g_ctx = command_context();
        g_ctx.use_color = false;
        g_ctx.out = &g_out;
        g_ctx.prompt_handler = &g_expand_prompt;
        g_ctx.io_handler = &g_io_prompt;
        g_ctx.priority_prompter = wasm_priority_prompter;
        g_has_level = false;

        deserialize_state_bytes(raw, g_ctx.env_stack, g_ctx.undo_history, g_ctx.history_cursor,
                                g_ctx.save_history, g_ctx.perm_bin, g_ctx.temp_bin, false);
        return "{\"ok\":true,\"state\":" + build_state_json_inner() + "}";
    }catch(const std::exception& e){
        return "{\"ok\":false,\"error\":" + json_escape(e.what()) + "}";
    }
}

EMSCRIPTEN_BINDINGS(itp_wasm){
    emscripten::function("init_creative", &wasm_init_creative);
    emscripten::function("get_games_catalog", &wasm_get_games_catalog);
    emscripten::function("load_game_level", &wasm_load_game_level);
    emscripten::function("run_cmd", &wasm_run_cmd);
    emscripten::function("get_state", &wasm_get_state);
    emscripten::function("export_state_b64", &wasm_export_state_b64);
    emscripten::function("import_state_b64", &wasm_import_state_b64);
}
