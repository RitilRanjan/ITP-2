#include "Commands.h"
#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <filesystem>
#include <sstream>

static constexpr size_t INVALID_SYM = static_cast<size_t>(-1);

// Transaction rollback guard: restores symbol_table, rule_table, and stack frame count on throw.
struct CmdTxGuard{
    ve& stack;
    size_t sym_sz;
    size_t rule_sz;
    size_t stack_sz;
    bool committed = false;

    explicit CmdTxGuard(ve& st)
        : stack(st), sym_sz(symbol_table.size()), rule_sz(rule_table.size()), stack_sz(st.size()){}
    ~CmdTxGuard(){
        if(committed) return;
        while(stack.size() > stack_sz) stack.pop_back();
        rollback_to_sizes(sym_sz, rule_sz);
    }
    void commit(){ committed = true; }
};

static inline bool is_ws(char c){
    return c == ' ' || c == '\t' || c == '\r';
}

parsed_command parse_command_line(const string& line){
    parsed_command pc;
    size_t i = 0, n = line.size();
    while(i < n && is_ws(line[i])) ++i;
    if(i == n) return pc;

    size_t cmd_start = i;
    while(i < n && !is_ws(line[i])) ++i;
    pc.cmd = line.substr(cmd_start, i - cmd_start);

    while(i < n && is_ws(line[i])) ++i;
    pc.raw_rest = (i < n) ? line.substr(i) : "";

    size_t j = 0, m = pc.raw_rest.size();
    while(j < m){
        while(j < m && is_ws(pc.raw_rest[j])) ++j;
        if(j >= m) break;
        if(pc.raw_rest[j] == '"'){
            size_t close = pc.raw_rest.find('"', j + 1);
            if(close == string::npos) throw runtime_error("Unclosed double quote in command");
            pc.args.push_back(pc.raw_rest.substr(j + 1, close - j - 1));
            j = close + 1;
        }else{
            size_t ws_start = j;
            while(j < m && !is_ws(pc.raw_rest[j]) && pc.raw_rest[j] != '"') ++j;
            pc.args.push_back(pc.raw_rest.substr(ws_start, j - ws_start));
        }
    }
    return pc;
}

static size_t sym_of(const string& name){
    auto it = symbol_map.find(name);
    return it == symbol_map.end() ? INVALID_SYM : it->second;
}

static size_t find_rule_id(size_t lhs, const vs_t& rhs){
    auto it = rule_map.lower_bound(production_rule(lhs, rhs, -FLT_MAX));
    if(it != rule_map.end() && it->first.LHS == lhs && it->first.RHS == rhs) return it->second;
    throw runtime_error("Missing required CFG rule");
}

static bool parse_pos_int(const string& s, size_t& out){
    if(s.empty()) return false;
    for(char c:s) if(!std::isdigit(static_cast<unsigned char>(c))) return false;
    size_t val = std::stoull(s);
    if(val == 0) return false;
    out = val;
    return true;
}

static void require_unused_name(const string& name){
    if(name.empty() || symbol_map.count(name) || pre_defined_map.count(name))
        throw runtime_error("Symbol name already exists or is reserved: " + name);
    vps_ts toks = split(name);
    if(toks.size() != 1 || toks[0].second != name)
        throw runtime_error("Nickname must be a single valid token: " + name);
}

static size_t require_existing(const string& name){
    auto it = symbol_map.find(name);
    if(it == symbol_map.end()) throw runtime_error("Unknown symbol: " + name);
    return it->second;
}

static size_t require_formula_with_ast(const string& name){
    size_t id = require_existing(name);
    if(!is_provable_formula_symbol(id))
        throw runtime_error("Expected formula or formula schema: " + name);
    auto it = ast_table.find(id);
    if(it == ast_table.end() || !it->second)
        throw runtime_error("Formula schema has no definition AST: " + name);
    return id;
}

static size_t require_term_or_formula_ast(const string& name, bool& is_formula){
    size_t id = require_existing(name);
    if(is_provable_formula_symbol(id)){
        is_formula = true;
    }else if(is_term_or_term_schema(id)){
        is_formula = false;
    }else{
        throw runtime_error("Expected term or formula: " + name);
    }
    if(is_formula && (!ast_table.count(id) || !ast_table[id]))
        throw runtime_error("Object has no definition AST: " + name);
    return id;
}

static u_pn get_expr_ast_copy(size_t sym_id, bool is_formula){
    auto it = ast_table.find(sym_id);
    if(it != ast_table.end() && it->second) return copy_ast(it->second.get());
    size_t start = pre_defined_map.at(is_formula ? "F" : "T");
    auto res = parse_tokens({sym_id}, {0}, start);
    auto p_it = pre_defined_map.at("P");
    auto p_node = std::make_unique<Internal>();
    p_node->rule_id = find_rule_id(p_it, {start});
    p_node->children.push_back(std::move(res));
    return p_node;
}

static const node* unwrap_p(const node* n){
    size_t p_id = pre_defined_map.at("P");
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() == 1 && rule_table[in->rule_id]->first.LHS == p_id) n = in->children[0].get();
        else break;
    }
    return n;
}

static const node* unwrap_f(const node* n){
    size_t lp = sym_of("("), rp = sym_of(")");
    while(true){
        n = unwrap_p(n);
        const auto* in = dynamic_cast<const Internal*>(n);
        if(in && in->children.size() == 3){
            const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
            const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
            if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp){
                n = in->children[1].get();
                continue;
            }
        }
        break;
    }
    return n;
}

static u_pn wrap_p(u_pn inner, const string& child_nt){
    size_t p_id = pre_defined_map.at("P"), c_id = pre_defined_map.at(child_nt);
    const auto* in = dynamic_cast<const Internal*>(inner.get());
    if(in && rule_table[in->rule_id]->first.LHS == p_id) return inner;
    auto res = std::make_unique<Internal>();
    res->rule_id = find_rule_id(p_id, {c_id});
    res->children.push_back(std::move(inner));
    return res;
}

static u_pn mk_leaf(size_t id, size_t space = 0){
    auto lf = std::make_unique<leaf>();
    lf->symbol_id = id;
    lf->space = space;
    return lf;
}

static u_pn mk_internal(size_t rule_id, vu_pn ch){
    auto in = std::make_unique<Internal>();
    in->rule_id = rule_id;
    in->children = std::move(ch);
    return in;
}

static u_pn wrap_f_paren(u_pn f);
static bool needs_f_parens(const node* n);
static void set_lead_sp(node* n, size_t sp);
static const node* unwrap_p(const node* n);
static size_t sym_of(const string& s);
static size_t find_rule_id(size_t lhs, const vs_t& rhs);

static u_pn make_bin_formula(const node* lhs_raw, const string& op, const node* rhs_raw){
    size_t f_id = pre_defined_map.at("F"), op_id = sym_of(op);
    u_pn l = copy_ast(unwrap_f(lhs_raw));
    u_pn r = copy_ast(unwrap_f(rhs_raw));
    if(needs_f_parens(l.get())) l = wrap_f_paren(std::move(l));
    if(needs_f_parens(r.get())) r = wrap_f_paren(std::move(r));
    set_lead_sp(l.get(), 0);
    set_lead_sp(r.get(), 0);
    vu_pn ch;
    ch.push_back(std::move(l));
    ch.push_back(mk_leaf(op_id, 0));
    ch.push_back(std::move(r));
    return mk_internal(find_rule_id(f_id, {f_id, op_id, f_id}), std::move(ch));
}

static u_pn wrap_f_paren(u_pn f){
    size_t f_id = pre_defined_map.at("F"), lp = sym_of("("), rp = sym_of(")");
    vu_pn ch;
    ch.push_back(mk_leaf(lp, 0));
    ch.push_back(std::move(f));
    ch.push_back(mk_leaf(rp, 0));
    return mk_internal(find_rule_id(f_id, {lp, f_id, rp}), std::move(ch));
}

static bool needs_f_parens(const node* n){
    const auto* in = dynamic_cast<const Internal*>(unwrap_p(n));
    if(!in || in->children.size() != 3) return false;
    const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
    const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
    if(l0 && l2 && l0->symbol_id == sym_of("(") && l2->symbol_id == sym_of(")")) return false;
    if(l0 && (l0->symbol_id == sym_of("∀") || l0->symbol_id == sym_of("∃"))) return true;
    const auto* l1 = dynamic_cast<const leaf*>(in->children[1].get());
    return l1 && (l1->symbol_id == sym_of("∧") || l1->symbol_id == sym_of("∨") ||
                  l1->symbol_id == sym_of("⇒") || l1->symbol_id == sym_of("⇔") ||
                  l1->symbol_id == sym_of("=") || l1->symbol_id == sym_of("∈"));
}

static void set_lead_sp(node* n, size_t sp){
    while(auto* in = dynamic_cast<Internal*>(n)){
        if(in->children.empty()) return;
        n = in->children[0].get();
    }
    if(auto* lf = dynamic_cast<leaf*>(n)) lf->space = sp;
}

static size_t save_new_expr_symbol(const string& nick, u_pn ast, bool is_formula, const vs* opt_long_name = nullptr){
    require_unused_name(nick);
    size_t lhs = pre_defined_map.at(is_formula ? "F" : "U");
    size_t id = symbol_table.size();
    symbol_map[nick] = id;
    symbol_table.emplace_back(nick, is_formula ? stype::fo : stype::tm);
    size_t rid = add_rule(lhs, {id}, 0.0f);
    rule_to_symbol[rid] = id;
    symbol_to_rule[id] = rid;
    if(opt_long_name) long_names[id] = *opt_long_name;
    set_lead_sp(ast.get(), 0);
    ast_table[id] = wrap_p(std::move(ast), is_formula ? "F" : "T");
    compute_var_summary(id);
    return id;
}

static void check_in_place_allowed(const ve& stack, size_t sym_id){
    if(sym_id < stack.back().symbol_start)
        throw runtime_error("Cannot modify object created in an outer environment in-place");
    if(has_dependents_after(sym_id))
        throw runtime_error("Cannot modify object in-place because later objects depend on it");
}

static void replace_ast_in_place_ctx(command_context& ctx, size_t sym_id, u_pn new_ast){
    if(ctx.active_destroyed_sink){
        RecycleRecord rec;
        rec.kind = RecycleKind::ReplacedAst;
        rec.sym_id = sym_id;
        if(auto it = ast_table.find(sym_id); it != ast_table.end() && it->second)
            rec.ast = std::move(it->second);
        ctx.active_destroyed_sink->push_back(std::move(rec));
    }
    set_lead_sp(new_ast.get(), 0);
    ast_table[sym_id] = wrap_p(std::move(new_ast), "F");
    compute_var_summary(sym_id);
}

static size_t cascade_proven(command_context& ctx, size_t sym_id){
    return mark_proven_and_cascade_recorded(ctx.env_stack, sym_id, ctx.active_destroyed_sink);
}

static void pop_mission_recorded(command_context& ctx){
    pop_active_env_recorded(ctx.env_stack, ctx.active_destroyed_sink);
}

static size_t extract_single_var(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() != 1) return INVALID_SYM;
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    if(!lf) return INVALID_SYM;
    stype t = symbol_table[lf->symbol_id].type;
    return (t == stype::nv || t == stype::av) ? lf->symbol_id : INVALID_SYM;
}

static bool decomp_bin(const node* n, size_t op_id, const node*& l, const node*& r){
    if(op_id == INVALID_SYM) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[1].get());
    if(!op || op->symbol_id != op_id) return false;
    l = in->children[0].get(); r = in->children[2].get();
    return true;
}

static bool decomp_unary(const node* n, size_t op_id, const node*& c){
    if(op_id == INVALID_SYM) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 2) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || op->symbol_id != op_id) return false;
    c = in->children[1].get();
    return true;
}

static bool decomp_quant(const node* n, size_t q_id, size_t& out_v, const node*& body){
    if(q_id == INVALID_SYM) return false;
    const auto* in = dynamic_cast<const Internal*>(unwrap_f(n));
    if(!in || in->children.size() != 3) return false;
    const auto* q = dynamic_cast<const leaf*>(in->children[0].get());
    if(!q || q->symbol_id != q_id) return false;
    out_v = extract_single_var(in->children[1].get());
    if(out_v == INVALID_SYM) return false;
    body = in->children[2].get();
    return true;
}

// Allocate fresh variable to avoid binder capture when instantiating a formula body with a term.
static size_t alloc_temp_clean_nv(const unordered_set<size_t>& avoid){
    for(size_t k=0; ; ++k){
        string name = "_a" + std::to_string(k);
        if(symbol_map.count(name) || pre_defined_map.count(name)) continue;
        size_t id = symbol_table.size();
        symbol_map[name] = id;
        symbol_table.emplace_back(name, stype::nv);
        add_rule(pre_defined_map.at("V"), {id}, 0.0f);
        if(!avoid.count(id)) return id;
    }
}

static u_pn alpha_avoid_capture_and_subst(const node* body, size_t x_var, const node* rep_term){
    subst_result sr = substitute_term_for_var(body, x_var, rep_term, 0);
    if(!sr.satisfiability_changed) return std::move(sr.ast);

    var_summary rvs = analyze_variables(rep_term);
    unordered_set<size_t> tfree = std::move(rvs.explicit_free);
    for(size_t v:rvs.implicit_free) tfree.insert(v);

    var_summary bvs = analyze_variables(body);
    unordered_set<size_t> avoid = tfree;
    for(size_t v:bvs.explicit_free) avoid.insert(v);
    for(size_t v:bvs.explicit_bound) avoid.insert(v);
    for(size_t v:bvs.implicit_free) avoid.insert(v);
    for(size_t v:bvs.implicit_bound) avoid.insert(v);

    u_pn safe_body = copy_ast(body);
    for(size_t bv:tfree){
        if(bvs.explicit_bound.count(bv)){
            size_t nv = alloc_temp_clean_nv(avoid);
            avoid.insert(nv);
            safe_body = change_bound_var(safe_body.get(), bv, nv, 0).ast;
        }
    }
    subst_result sr2 = substitute_term_for_var(safe_body.get(), x_var, rep_term, 0);
    if(sr2.satisfiability_changed)
        throw runtime_error("Variable capture could not be avoided in substitution");
    return std::move(sr2.ast);
}

static float ask_priority(command_context& ctx, const string& desc, float used){
    if(ctx.priority_prompter) return ctx.priority_prompter(desc, used);
    std::cout << "Duplicate rule clash (" << desc << ") at priority " << used
              << ". Enter new priority: ";
    string line;
    if(!std::getline(std::cin, line)) throw runtime_error("EOF reading priority");
    return std::stof(line);
}

// ======================= Individual Command Implementations =======================

static string fmt_ast_msg(const command_context& ctx, size_t id){
    if(auto it = ast_table.find(id); it != ast_table.end() && it->second)
        return pretty_print_colored(it->second.get(), ctx.use_color);
    if(auto rit = raw_macro_defs.find(id); rit != raw_macro_defs.end()){
        string s = format_lexed_tokens(rit->second);
        return ctx.use_color ? ("\033[36m" + s + "\033[0m") : s;
    }
    return "";
}

static string fmt_stype_label(stype t){
    switch(t){
        case stype::nv: return "variable";
        case stype::av: return "assumed variable";
        case stype::pv: return "variable placeholder";
        case stype::pt: return "term placeholder";
        case stype::pu: return "non-variable term placeholder";
        case stype::pf: return "formula placeholder";
        case stype::dv: return "distinct variable placeholder";
        case stype::dt: return "distinct term placeholder";
        case stype::du: return "distinct non-variable term placeholder";
        case stype::df: return "distinct formula placeholder";
        case stype::tm: return "term";
        case stype::ts: return "term schema";
        case stype::fm: return "function macro";
        case stype::fs: return "function schema";
        case stype::fo: return "formula";
        case stype::fos: return "formula schema";
        case stype::rm: return "relation macro";
        case stype::rs: return "relation schema";
        default: return "symbol";
    }
}

static bool cmd_create_simple_batch(command_context& ctx, const parsed_command& pc, stype kind, const string& lhs_nt){
    if(pc.args.empty()) throw runtime_error(pc.cmd + " requires at least 1 name");
    CmdTxGuard tx(ctx.env_stack);
    for(const string& name:pc.args){
        require_unused_name(name);
        size_t id = symbol_table.size();
        symbol_map[name] = id;
        symbol_table.emplace_back(name, kind);
        if(!lhs_nt.empty()) add_rule(pre_defined_map.at(lhs_nt), {id}, 0.0f);
    }
    tx.commit();
    string list_str;
    for(size_t i=0; i<pc.args.size(); ++i){
        if(i > 0) list_str += ", ";
        list_str += pc.args[i];
    }
    *ctx.out << (ctx.use_color ? "\033[32m" : "")
             << "Created " << fmt_stype_label(kind) << (pc.args.size() > 1 ? "s: " : ": ") << list_str << "."
             << (ctx.use_color ? "\033[0m" : "") << "\n";
    return true;
}

static bool cmd_cR(command_context& ctx, const parsed_command& pc){
    if(pc.raw_rest.empty()) throw runtime_error("Usage: cR <name> <pattern>");
    size_t i = 0, n = pc.raw_rest.size();
    while(i < n && !is_ws(pc.raw_rest[i])) ++i;
    string name = pc.raw_rest.substr(0, i);
    while(i < n && is_ws(pc.raw_rest[i])) ++i;
    string pat = (i < n) ? pc.raw_rest.substr(i) : "";
    if(pat.size() >= 2 && pat.front() == '"' && pat.back() == '"') pat = pat.substr(1, pat.size() - 2);
    if(pat.empty()) throw runtime_error("Usage: cR <name> <pattern>");

    CmdTxGuard tx(ctx.env_stack);
    register_repetition(name, pat, 0.0f);
    tx.commit();
    *ctx.out << (ctx.use_color ? "\033[32m" : "")
             << "Created repetition placeholder '" << name << "' := \"" << pat << "\"."
             << (ctx.use_color ? "\033[0m" : "") << "\n";
    return true;
}

static bool cmd_def_macro(command_context& ctx, const parsed_command& pc, bool is_func){
    if(pc.raw_rest.empty()) throw runtime_error("Usage: " + pc.cmd + " <nick> [\"signature\"] [def]");
    size_t i = 0, n = pc.raw_rest.size();
    while(i < n && !is_ws(pc.raw_rest[i]) && pc.raw_rest[i] != '"') ++i;
    string nick = pc.raw_rest.substr(0, i);
    require_unused_name(nick);

    while(i < n && is_ws(pc.raw_rest[i])) ++i;
    string sig, def_str;
    bool is_long = false;
    if(i < n && pc.raw_rest[i] == '"'){
        is_long = true;
        size_t close = pc.raw_rest.find('"', i + 1);
        if(close == string::npos) throw runtime_error("Unclosed signature quote in " + pc.cmd);
        sig = pc.raw_rest.substr(i + 1, close - i - 1);
        size_t j = close + 1;
        while(j < n && is_ws(pc.raw_rest[j])) ++j;
        def_str = (j < n) ? pc.raw_rest.substr(j) : "";
    }else{
        sig = nick;
        def_str = (i < n) ? pc.raw_rest.substr(i) : "";
    }

    CmdTxGuard tx(ctx.env_stack);
    float prio = 0.0f;
    // Detect priority clash at 0.0f before registering and resolve recursively if needed
    {
        size_t s_sz = symbol_table.size();
        auto [sig_sp, sig_toks] = lexer(sig, symbol_table, true);
        (void)sig_sp;
        vs_t probe_rhs = create_production_rule_RHS(sig_toks, false);
        size_t lhs_id = pre_defined_map.at(is_func ? "U" : "F");
        rollback_to_sizes(s_sz, rule_table.size());
        while(rule_map.count(production_rule(lhs_id, probe_rhs, prio))){
            prio = ask_priority(ctx, sig, prio);
        }
    }

    size_t id = register_macro(nick, is_func ? "U" : "F", sig, def_str,
                               is_func ? stype::fm : stype::rm, prio);
    if(is_long){
        vps_ts sig_parts = split(sig);
        vs words;
        for(const auto& p:sig_parts) words.push_back(p.second);
        long_names[id] = std::move(words);
    }
    tx.commit();
    string body_str = fmt_ast_msg(ctx, id);
    *ctx.out << (ctx.use_color ? "\033[32m" : "")
             << "Created " << fmt_stype_label(symbol_table[id].type) << " '" << nick << "'"
             << (is_long ? (" \"" + sig + "\"") : "")
             << (ctx.use_color ? "\033[0m" : "");
    if(!body_str.empty()) *ctx.out << " := " << body_str;
    *ctx.out << "\n";
    return true;
}

static void check_axiom_unlocked(const command_context& ctx, const string& ax_name){
    if(ctx.game.active && ctx.game.locked_axioms.count(ax_name))
        throw runtime_error("Axiom '" + ax_name + "' is locked in this level");
}

static void check_rule_unlocked(const command_context& ctx, const string& rule_name){
    if(!ctx.game.active) return;
    bool locked = ctx.game.locked_rules.count(rule_name) > 0;
    if(!locked && (rule_name == "PC" || rule_name == "PC1"))
        locked = ctx.game.locked_rules.count("PC") > 0 || ctx.game.locked_rules.count("PC1") > 0;
    if(locked) throw runtime_error("Inference rule '" + rule_name + "' is locked in this level");
}

static string cmd_paint(const command_context& ctx, const string& code, const string& s){
    return ctx.use_color ? (code + s + "\033[0m") : s;
}

static bool try_prove_by_axiom(command_context& ctx, size_t f_id, const string& f_name, const string& ax_name){
    check_axiom_unlocked(ctx, ax_name);
    bool ok = check_axiom(ax_name, ast_table[f_id].get());
    if(ok){
        size_t popped = cascade_proven(ctx, f_id);
        *ctx.out << cmd_paint(ctx, "\033[1;32m", "Proved " + f_name + " by axiom " + ax_name + ".") << "\n";
        if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    }else{
        *ctx.out << cmd_paint(ctx, "\033[1;31m", "Failed to prove " + f_name + " by axiom " + ax_name + ".") << "\n";
    }
    return ok;
}

static bool try_prove_by_rule(command_context& ctx, size_t g_id, const string& g_name,
                              const string& rule_name, const vs& prem_names){
    check_rule_unlocked(ctx, rule_name);
    vector<const node*> prems;
    prems.reserve(prem_names.size());
    for(const string& pn:prem_names){
        size_t pid = require_formula_with_ast(pn);
        if(!is_proven_anywhere(ctx.env_stack, pid))
            throw runtime_error("Premise is not proven: " + pn);
        prems.push_back(ast_table[pid].get());
    }
    bool ok = check_inference_rule(rule_name, prems, ast_table[g_id].get(), ctx.env_stack.back().assumed_vars);
    if(ok){
        size_t popped = cascade_proven(ctx, g_id);
        *ctx.out << cmd_paint(ctx, "\033[1;32m", "Proved " + g_name + " by rule " + rule_name + ".") << "\n";
        if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    }else{
        *ctx.out << cmd_paint(ctx, "\033[1;31m", "Failed to prove " + g_name + " by rule " + rule_name + ".") << "\n";
    }
    return ok;
}

static bool cmd_ua(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 2) throw runtime_error("Usage: ua <f1> <axiom>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    try_prove_by_axiom(ctx, f1, pc.args[0], pc.args[1]);
    return true;
}

static bool cmd_ir(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() < 2) throw runtime_error("Usage: ir <goal> <rule> [p1 ... pn]");
    size_t g1 = require_formula_with_ast(pc.args[0]);
    vs prem_names(pc.args.begin() + 2, pc.args.end());
    try_prove_by_rule(ctx, g1, pc.args[0], pc.args[1], prem_names);
    return true;
}

static bool cmd_epsilon(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 3) throw runtime_error("Usage: epsilon <f1> <t1> <f2>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    if(!is_proven_anywhere(ctx.env_stack, f1)) throw runtime_error("Formula is not proven: " + pc.args[0]);

    size_t x = 0;
    const node* fx = nullptr;
    if(!decomp_quant(ast_table[f1].get(), sym_of("∃"), x, fx))
        throw runtime_error("Formula must be of the form ∃x f(x)");

    CmdTxGuard tx(ctx.env_stack);
    require_unused_name(pc.args[1]);
    require_unused_name(pc.args[2]);

    // Build ε x f(x) AST
    size_t t_id = pre_defined_map.at("T"), v_id = pre_defined_map.at("V"), f_id = pre_defined_map.at("F");
    size_t eps_id = sym_of("ε");
    vu_pn vch; vch.push_back(mk_leaf(x, 0));
    u_pn vn = mk_internal(find_rule_id(v_id, {x}), std::move(vch));
    u_pn body_copy = wrap_f_paren(copy_ast(unwrap_f(fx)));
    set_lead_sp(body_copy.get(), 1);
    vu_pn ech; ech.push_back(mk_leaf(eps_id, 0)); ech.push_back(std::move(vn)); ech.push_back(std::move(body_copy));
    u_pn eps_term = mk_internal(find_rule_id(t_id, {eps_id, v_id, f_id}), std::move(ech));

    size_t t1_id = save_new_expr_symbol(pc.args[1], std::move(eps_term), false);
    u_pn f2_ast = alpha_avoid_capture_and_subst(fx, x, ast_table[t1_id].get());
    size_t f2_id = save_new_expr_symbol(pc.args[2], std::move(f2_ast), true);
    mark_proven_and_cascade_recorded(ctx.env_stack, f2_id, ctx.active_destroyed_sink);
    tx.commit();
    *ctx.out << (ctx.use_color ? "\033[1;32m" : "")
             << "Created term '" << pc.args[1] << "'" << (ctx.use_color ? "\033[0m" : "")
             << " := " << fmt_ast_msg(ctx, t1_id)
             << (ctx.use_color ? "\033[1;32m" : "") << " and proved '" << pc.args[2] << "'"
             << (ctx.use_color ? "\033[0m" : "") << " := " << fmt_ast_msg(ctx, f2_id) << "\n";
    return true;
}

static bool cmd_iota(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 5) throw runtime_error("Usage: iota <f1> <t1> <f2> <v1> <f3>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    if(!is_proven_anywhere(ctx.env_stack, f1)) throw runtime_error("Formula is not proven: " + pc.args[0]);

    size_t x = 0;
    const node *ex_body = nullptr, *c1 = nullptr, *c2 = nullptr;
    if(!decomp_quant(ast_table[f1].get(), sym_of("∃"), x, ex_body) ||
       !decomp_bin(ex_body, sym_of("∧"), c1, c2))
        throw runtime_error("Formula must be of form ∃x (f(x) ∧ ∀y (f(y) ⇒ x = y))");

    auto check_uniq = [&](const node* cand_fx, const node* cand_uq, const node*& out_fx){
        size_t y = 0;
        const node *yb = nullptr, *yl = nullptr, *yr = nullptr, *eql = nullptr, *eqr = nullptr;
        if(!decomp_quant(cand_uq, sym_of("∀"), y, yb) || !decomp_bin(yb, sym_of("⇒"), yl, yr)) return false;
        if(!decomp_bin(yr, sym_of("="), eql, eqr)) return false;
        size_t ex1 = extract_single_var(eql), ex2 = extract_single_var(eqr);
        if(!((ex1 == x && ex2 == y) || (ex1 == y && ex2 == x))) return false;
        if(x != y){
            subst_result sr = change_free_var(cand_fx, x, y, 0);
            if(sr.satisfiability_changed || !ast_equals(sr.ast.get(), yl, true)) return false;
        }else if(!ast_equals(cand_fx, yl, true)) return false;
        out_fx = cand_fx;
        return true;
    };

    const node* fx = nullptr;
    if(!check_uniq(c1, c2, fx) && !check_uniq(c2, c1, fx))
        throw runtime_error("Formula does not match unique existence pattern for iota");

    CmdTxGuard tx(ctx.env_stack);
    require_unused_name(pc.args[1]);
    require_unused_name(pc.args[2]);
    require_unused_name(pc.args[4]);

    size_t v1_id = INVALID_SYM;
    if(auto vit = symbol_map.find(pc.args[3]); vit != symbol_map.end()){
        stype vt = symbol_table[vit->second].type;
        if(vt != stype::nv && vt != stype::av) throw runtime_error("Expected variable for v1: " + pc.args[3]);
        v1_id = vit->second;
    }else{
        require_unused_name(pc.args[3]);
        v1_id = symbol_table.size();
        symbol_map[pc.args[3]] = v1_id;
        symbol_table.emplace_back(pc.args[3], stype::nv);
        add_rule(pre_defined_map.at("V"), {v1_id}, 0.0f);
    }

    var_summary f1_vs = analyze_variables(ast_table[f1].get());
    if(f1_vs.explicit_free.count(v1_id) || f1_vs.implicit_free.count(v1_id))
        throw runtime_error("Variable v1 cannot be free in f1: " + pc.args[3]);

    size_t t_id = pre_defined_map.at("T"), v_id = pre_defined_map.at("V"), f_id = pre_defined_map.at("F");
    size_t iota_id = sym_of("ι"), eq_id = sym_of("="), iff_id = sym_of("⇔"), all_id = sym_of("∀");
    vu_pn vch; vch.push_back(mk_leaf(x, 0));
    u_pn vn = mk_internal(find_rule_id(v_id, {x}), std::move(vch));
    u_pn body_copy = wrap_f_paren(copy_ast(unwrap_f(fx)));
    set_lead_sp(body_copy.get(), 1);
    vu_pn ich; ich.push_back(mk_leaf(iota_id, 0)); ich.push_back(std::move(vn)); ich.push_back(std::move(body_copy));
    u_pn iota_term = mk_internal(find_rule_id(t_id, {iota_id, v_id, f_id}), std::move(ich));

    size_t t1_id = save_new_expr_symbol(pc.args[1], std::move(iota_term), false);
    u_pn f2_ast = alpha_avoid_capture_and_subst(fx, x, ast_table[t1_id].get());
    size_t f2_id = save_new_expr_symbol(pc.args[2], std::move(f2_ast), true);

    // f3 := ∀v1 (f(v1) ⇔ v1 = t1)
    u_pn v1_term = parse_tokens({v1_id}, {0}, t_id);
    u_pn fv1 = alpha_avoid_capture_and_subst(fx, x, v1_term.get());
    if(needs_f_parens(fv1.get())) fv1 = wrap_f_paren(std::move(fv1));
    u_pn t1_term = parse_tokens({t1_id}, {1}, t_id);
    vu_pn eqch; eqch.push_back(parse_tokens({v1_id}, {0}, t_id)); eqch.push_back(mk_leaf(eq_id, 1)); eqch.push_back(std::move(t1_term));
    u_pn eq_v_t = mk_internal(find_rule_id(f_id, {t_id, eq_id, t_id}), std::move(eqch));
    eq_v_t = wrap_f_paren(std::move(eq_v_t));
    set_lead_sp(eq_v_t.get(), 1);
    vu_pn iff_ch; iff_ch.push_back(std::move(fv1)); iff_ch.push_back(mk_leaf(iff_id, 1)); iff_ch.push_back(std::move(eq_v_t));
    u_pn iff_f = wrap_f_paren(mk_internal(find_rule_id(f_id, {f_id, iff_id, f_id}), std::move(iff_ch)));
    set_lead_sp(iff_f.get(), 1);
    vu_pn v1ch; v1ch.push_back(mk_leaf(v1_id, 0));
    u_pn v1n = mk_internal(find_rule_id(v_id, {v1_id}), std::move(v1ch));
    vu_pn allch; allch.push_back(mk_leaf(all_id, 0)); allch.push_back(std::move(v1n)); allch.push_back(std::move(iff_f));
    u_pn f3_ast = mk_internal(find_rule_id(f_id, {all_id, v_id, f_id}), std::move(allch));

    size_t f3_id = save_new_expr_symbol(pc.args[4], std::move(f3_ast), true);
    cascade_proven(ctx, f2_id);
    cascade_proven(ctx, f3_id);
    tx.commit();
    *ctx.out << (ctx.use_color ? "\033[1;32m" : "")
             << "Created term '" << pc.args[1] << "'" << (ctx.use_color ? "\033[0m" : "")
             << " := " << fmt_ast_msg(ctx, t1_id)
             << (ctx.use_color ? "\033[1;32m" : "") << "; proved '" << pc.args[2] << "'"
             << (ctx.use_color ? "\033[0m" : "") << " := " << fmt_ast_msg(ctx, f2_id)
             << (ctx.use_color ? "\033[1;32m" : "") << " and '" << pc.args[4] << "'"
             << (ctx.use_color ? "\033[0m" : "") << " := " << fmt_ast_msg(ctx, f3_id) << "\n";
    return true;
}

static bool cmd_fold(command_context& ctx, const parsed_command& pc){
    if(pc.args.empty() || pc.args.size() > 4)
        throw runtime_error("Usage: fold <macro> [n] [<expr> <new_name>] | fold <macro> [n] [<new_target>]");

    size_t macro_id = require_existing(pc.args[0]);
    bool target_mode = false;
    size_t n = 0;
    size_t expr_id = INVALID_SYM;
    string out_name;

    if(pc.args.size() == 1){
        target_mode = true;
    }else if(pc.args.size() == 2){
        target_mode = true;
        if(!parse_pos_int(pc.args[1], n)) out_name = pc.args[1];
    }else if(pc.args.size() == 3){
        if(parse_pos_int(pc.args[1], n)){
            target_mode = true;
            out_name = pc.args[2];
        }else{
            target_mode = false;
            bool is_f = false;
            expr_id = require_term_or_formula_ast(pc.args[1], is_f);
            out_name = pc.args[2];
        }
    }else{
        if(!parse_pos_int(pc.args[1], n)) throw runtime_error("Expected positive integer occurrence index n");
        bool is_f = false;
        expr_id = require_term_or_formula_ast(pc.args[2], is_f);
        out_name = pc.args[3];
    }

    CmdTxGuard tx(ctx.env_stack);
    if(target_mode){
        if(ctx.env_stack.size() <= 1) throw runtime_error("Target mode of fold cannot be used in root environment");
        size_t tid = ctx.env_stack.back().target;
        subst_result res = expand_nth_macro(ast_table[tid].get(), macro_id, n, ctx.prompt_handler);
        if(out_name.empty()){
            check_in_place_allowed(ctx.env_stack, tid);
            replace_ast_in_place_ctx(ctx, tid, std::move(res.ast));
            *ctx.out << cmd_paint(ctx, "\033[32m", "Expanded target '" + symbol_table[tid].name + "'")
                     << " := " << fmt_ast_msg(ctx, tid) << "\n";
        }else{
            const vs* ln = long_names.count(tid) ? &long_names[tid] : nullptr;
            size_t new_id = save_new_expr_symbol(out_name, std::move(res.ast), true, ln);
            ctx.env_stack.back().target = new_id;
            *ctx.out << cmd_paint(ctx, "\033[32m", "Created expanded target '" + out_name + "'")
                     << " := " << fmt_ast_msg(ctx, new_id) << "\n";
        }
        tx.commit();
        return true;
    }

    bool is_f = is_provable_formula_symbol(expr_id);
    u_pn src_ast = get_expr_ast_copy(expr_id, is_f);
    subst_result res = expand_nth_macro(src_ast.get(), macro_id, n, ctx.prompt_handler);
    const vs* ln = long_names.count(expr_id) ? &long_names[expr_id] : nullptr;
    size_t new_id = save_new_expr_symbol(out_name, std::move(res.ast), is_f, ln);
    bool prop_ok = false;
    size_t popped = 0;
    if(is_f && is_proven_anywhere(ctx.env_stack, expr_id) && !res.satisfiability_changed){
        prop_ok = true;
        popped = cascade_proven(ctx, new_id);
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Expanded '" + pc.args[0] + "' into '" + out_name + "'")
             << " := " << fmt_ast_msg(ctx, new_id);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    else if(is_f && is_proven_anywhere(ctx.env_stack, expr_id) && res.satisfiability_changed)
        *ctx.out << " " << cmd_paint(ctx, "\033[33m", "(variable capture: unproven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool cmd_st_cb_ca(command_context& ctx, const parsed_command& pc, int mode){
    // mode: 0 = st, 1 = cb, 2 = ca
    if(pc.args.size() != 4 && pc.args.size() != 5)
        throw runtime_error("Usage: " + pc.cmd + " <v1> <rep> [n] <src> <dst>");

    size_t v1 = require_existing(pc.args[0]);
    if(symbol_table[v1].type != stype::nv && symbol_table[v1].type != stype::av)
        throw runtime_error("First argument must be a variable: " + pc.args[0]);

    size_t rep_id = require_existing(pc.args[1]);
    size_t n = 0;
    size_t idx_src = (pc.args.size() == 5) ? 3 : 2;
    if(pc.args.size() == 5 && !parse_pos_int(pc.args[2], n))
        throw runtime_error("Expected positive occurrence number n");

    bool is_f = false;
    size_t src_id = require_term_or_formula_ast(pc.args[idx_src], is_f);
    const string& dst_name = pc.args.back();

    CmdTxGuard tx(ctx.env_stack);
    u_pn src_ast = get_expr_ast_copy(src_id, is_f);
    subst_result res;
    if(mode == 0){
        if(!is_term_or_term_schema(rep_id) && symbol_table[rep_id].type != stype::nv && symbol_table[rep_id].type != stype::av)
            throw runtime_error("Second argument of st must be a term: " + pc.args[1]);
        u_pn rep_ast = get_expr_ast_copy(rep_id, false);
        res = substitute_term_for_var(src_ast.get(), v1, rep_ast.get(), n);
    }else{
        if(symbol_table[rep_id].type != stype::nv && symbol_table[rep_id].type != stype::av)
            throw runtime_error("Second argument of " + pc.cmd + " must be a variable");
        res = (mode == 1) ? change_bound_var(src_ast.get(), v1, rep_id, n)
                          : change_all_var(src_ast.get(), v1, rep_id, n);
    }

    const vs* ln = long_names.count(src_id) ? &long_names[src_id] : nullptr;
    size_t new_id = save_new_expr_symbol(dst_name, std::move(res.ast), is_f, ln);
    bool prop_ok = false;
    size_t popped = 0;
    if(is_f && is_proven_anywhere(ctx.env_stack, src_id) && !res.satisfiability_changed){
        prop_ok = true;
        popped = cascade_proven(ctx, new_id);
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Created '" + dst_name + "' via " + pc.cmd)
             << " := " << fmt_ast_msg(ctx, new_id);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    else if(res.satisfiability_changed)
        *ctx.out << " " << cmd_paint(ctx, "\033[33m", "(variable capture: unproven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool cmd_cnf_dnf(command_context& ctx, const parsed_command& pc, bool is_dnf){
    if(pc.args.size() != 2) throw runtime_error("Usage: " + pc.cmd + " <f1> <f2>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    CmdTxGuard tx(ctx.env_stack);
    u_pn res = is_dnf ? to_prenex_dnf(ast_table[f1].get()) : to_prenex_cnf(ast_table[f1].get());
    const vs* ln = long_names.count(f1) ? &long_names[f1] : nullptr;
    size_t f2 = save_new_expr_symbol(pc.args[1], std::move(res), true, ln);
    bool prop_ok = false;
    size_t popped = 0;
    if(is_proven_anywhere(ctx.env_stack, f1)){
        prop_ok = true;
        popped = cascade_proven(ctx, f2);
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Converted '" + pc.args[0] + "' to " + (is_dnf ? "DNF" : "CNF") + " '" + pc.args[1] + "'")
             << " := " << fmt_ast_msg(ctx, f2);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool parse_pos_double(const string& s, double& out){
    if(s.empty()) return false;
    try{
        size_t idx = 0;
        double v = std::stod(s, &idx);
        if(idx != s.size() || !std::isfinite(v) || v <= 0.0) return false;
        out = v;
        return true;
    }catch(...){
        return false;
    }
}

static bool try_prove_by_search(command_context& ctx, size_t f1_id, const string& f1_name,
                                double time_lim, size_t space_lim){
    vector<const node*> init_proven;
    unordered_set<size_t> seen_ids;
    for(auto it = ctx.env_stack.rbegin(); it != ctx.env_stack.rend(); ++it){
        for(size_t pid:it->proven){
            if(seen_ids.insert(pid).second){
                auto ait = ast_table.find(pid);
                if(ait != ast_table.end() && ait->second) init_proven.push_back(ait->second.get());
            }
        }
    }

    GraphSearchConfig cfg;
    cfg.time_limit_sec = time_lim;
    cfg.space_limit = space_lim;
    if(ctx.game.active){
        cfg.locked_axioms = ctx.game.locked_axioms;
        cfg.locked_rules = ctx.game.locked_rules;
    }

    GraphSearchResult res = run_graph_search(ast_table[f1_id].get(), init_proven,
                                             ctx.env_stack.back().assumed_vars, cfg);
    if(res.proved){
        size_t popped = cascade_proven(ctx, f1_id);
        *ctx.out << cmd_paint(ctx, "\033[1;32m",
            "Proved " + f1_name + " by search (" + res.reason +
            "; depth=" + std::to_string(res.depth_reached) +
            ", structs=" + std::to_string(res.generated_structures) + ").") << "\n";
        if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    }else{
        *ctx.out << cmd_paint(ctx, "\033[33m",
            "search did not prove " + f1_name + " (" + res.reason +
            "; depth=" + std::to_string(res.depth_reached) +
            ", structs=" + std::to_string(res.generated_structures) + ").") << "\n";
    }
    return res.proved;
}

static bool cmd_search(command_context& ctx, const parsed_command& pc){
    if(pc.args.empty() || pc.args.size() > 3)
        throw runtime_error("Usage: search <f1> [time_limit_sec] [space_limit]");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    double time_lim = 5.0;
    size_t space_lim = 2500;
    if(pc.args.size() >= 2 && !parse_pos_double(pc.args[1], time_lim))
        throw runtime_error("Expected positive numeric time_limit_sec in search: " + pc.args[1]);
    if(pc.args.size() >= 3 && !parse_pos_int(pc.args[2], space_lim))
        throw runtime_error("Expected positive integer space_limit in search: " + pc.args[2]);
    try_prove_by_search(ctx, f1, pc.args[0], time_lim, space_lim);
    return true;
}

static bool cmd_auto(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 1) throw runtime_error("Usage: auto <f1>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    CmdTxGuard tx(ctx.env_stack);
    bool ok = auto_prove(ast_table[f1].get());
    tx.commit();// commit any temp normalizer symbols if needed (note PropAbstraction cleans up temps)
    if(ok){
        size_t popped = cascade_proven(ctx, f1);
        *ctx.out << cmd_paint(ctx, "\033[1;32m", "Proved " + pc.args[0] + " by auto.") << "\n";
        if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    }else{
        *ctx.out << cmd_paint(ctx, "\033[33m", "auto failed to prove " + pc.args[0] + ".") << "\n";
    }
    return true;
}

static void check_rewr_capture_rec(const node* cur, const node* needle, const unordered_set<size_t>& active_free,
                                   unordered_set<size_t>& enclosing, size_t nth, size_t& count, bool& cap){
    if(!cur) return;
    if(ast_equals(cur, needle, false)){
        ++count;
        if(nth == 0 || count == nth){
            for(size_t fv:active_free) if(enclosing.count(fv)) cap = true;
        }
        return;
    }
    if(const auto* in = dynamic_cast<const Internal*>(cur)){
        size_t bv = INVALID_SYM;
        bool added_bv = false;
        if(in->children.size() == 3){
            const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
            if(op && (op->symbol_id == sym_of("∀") || op->symbol_id == sym_of("∃") ||
                      op->symbol_id == sym_of("ε") || op->symbol_id == sym_of("ι"))){
                bv = extract_single_var(in->children[1].get());
            }
        }
        unordered_set<size_t> added_mb;
        auto rit = rule_to_symbol.find(in->rule_id);
        if(rit != rule_to_symbol.end()){
            auto vit = var_table.find(rit->second);
            if(vit != var_table.end()){
                for(size_t v:vit->second.explicit_bound) if(enclosing.insert(v).second) added_mb.insert(v);
                for(size_t v:vit->second.implicit_bound) if(enclosing.insert(v).second) added_mb.insert(v);
            }
        }
        for(size_t i=0; i<in->children.size(); ++i){
            if(bv != INVALID_SYM && i == 2 && !enclosing.count(bv)){ enclosing.insert(bv); added_bv = true; }
            check_rewr_capture_rec(in->children[i].get(), needle, active_free, enclosing, nth, count, cap);
            if(added_bv && i == 2){ enclosing.erase(bv); added_bv = false; }
        }
        for(size_t v:added_mb) enclosing.erase(v);
    }
}

static bool cmd_simp(command_context& ctx, const parsed_command& pc, bool left_to_right){
    if(pc.args.size() != 3 && pc.args.size() != 4)
        throw runtime_error("Usage: " + pc.cmd + " <eq_or_iff_f1> [n] <src> <dst>");

    size_t f1 = require_formula_with_ast(pc.args[0]);
    if(!is_proven_anywhere(ctx.env_stack, f1))
        throw runtime_error("Simplification rule must already be proven: " + pc.args[0]);

    const node *lhs = nullptr, *rhs = nullptr;
    if(!decomp_bin(ast_table[f1].get(), sym_of("="), lhs, rhs) &&
       !decomp_bin(ast_table[f1].get(), sym_of("⇔"), lhs, rhs))
        throw runtime_error("Formula must be of the form t4 = t5 or f4 ⇔ f5");

    size_t n = 0;
    size_t src_idx = (pc.args.size() == 4) ? 2 : 1;
    if(pc.args.size() == 4 && !parse_pos_int(pc.args[1], n))
        throw runtime_error("Expected positive integer occurrence n");

    bool is_f = false;
    size_t src_id = require_term_or_formula_ast(pc.args[src_idx], is_f);
    const string& dst_name = pc.args.back();

    const node* needle = left_to_right ? lhs : rhs;
    const node* rep = left_to_right ? rhs : lhs;

    CmdTxGuard tx(ctx.env_stack);
    u_pn src_ast = get_expr_ast_copy(src_id, is_f);
    vector<ast_occurrence> occs = find_occurrences(src_ast.get(), needle, false);
    if(occs.empty() || n > occs.size())
        throw runtime_error("Matching occurrence not found in " + pc.args[src_idx]);

    var_summary nvs = analyze_variables(needle), rvs = analyze_variables(rep);
    unordered_set<size_t> active_free = std::move(nvs.explicit_free);
    for(size_t v:nvs.implicit_free) active_free.insert(v);
    for(size_t v:rvs.explicit_free) active_free.insert(v);
    for(size_t v:rvs.implicit_free) active_free.insert(v);

    unordered_set<size_t> enc;
    size_t c = 0;
    bool cap = false;
    check_rewr_capture_rec(src_ast.get(), needle, active_free, enc, n, c, cap);

    u_pn out_ast = replace_nth_occurrence(src_ast.get(), needle, rep, n, false);
    const vs* ln = long_names.count(src_id) ? &long_names[src_id] : nullptr;
    size_t new_id = save_new_expr_symbol(dst_name, std::move(out_ast), is_f, ln);
    bool prop_ok = false;
    size_t popped = 0;
    if(is_f && is_proven_anywhere(ctx.env_stack, src_id) && !cap){
        prop_ok = true;
        popped = cascade_proven(ctx, new_id);
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Simplified into '" + dst_name + "'")
             << " := " << fmt_ast_msg(ctx, new_id);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    else if(cap) *ctx.out << " " << cmd_paint(ctx, "\033[33m", "(variable capture: unproven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool cmd_mission(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 1) throw runtime_error("Usage: mission <f1>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    push_mission_env(ctx.env_stack, f1, f1);
    *ctx.out << cmd_paint(ctx, "\033[36m", "Opened mission for '" + pc.args[0] + "'")
             << " := " << fmt_ast_msg(ctx, f1) << "\n";
    return true;
}

static bool cmd_contra(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 3) throw runtime_error("Usage: contra <f1> <neg_f2> <bot_f3>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    CmdTxGuard tx(ctx.env_stack);
    require_unused_name(pc.args[1]);
    require_unused_name(pc.args[2]);

    push_mission_env(ctx.env_stack, INVALID_SYM, f1);
    size_t f_id = pre_defined_map.at("F"), neg_id = sym_of("¬"), bot_id = sym_of("⊥");

    u_pn f1_inner = copy_ast(unwrap_p(ast_table[f1].get()));
    if(needs_f_parens(f1_inner.get())) f1_inner = wrap_f_paren(std::move(f1_inner));
    set_lead_sp(f1_inner.get(), 0);
    vu_pn nch; nch.push_back(mk_leaf(neg_id, 0)); nch.push_back(std::move(f1_inner));
    u_pn neg_f1 = mk_internal(find_rule_id(f_id, {neg_id, f_id}), std::move(nch));
    size_t f2_id = save_new_expr_symbol(pc.args[1], std::move(neg_f1), true);
    ctx.env_stack.back().proven.insert(f2_id);

    var_summary f1_vs = analyze_variables(ast_table[f1].get());
    for(size_t v:f1_vs.explicit_free) ctx.env_stack.back().assumed_vars.insert(v);
    for(size_t v:f1_vs.implicit_free) ctx.env_stack.back().assumed_vars.insert(v);

    vu_pn bch; bch.push_back(mk_leaf(bot_id, 0));
    u_pn bot_ast = mk_internal(find_rule_id(f_id, {bot_id}), std::move(bch));
    size_t f3_id = save_new_expr_symbol(pc.args[2], std::move(bot_ast), true);
    ctx.env_stack.back().target = f3_id;
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[36m", "Opened contradiction mission for '" + pc.args[0] + "'; assumed '" + pc.args[1] + "'")
             << " := " << fmt_ast_msg(ctx, f2_id)
             << cmd_paint(ctx, "\033[36m", ", target '" + pc.args[2] + "'") << " := " << fmt_ast_msg(ctx, f3_id) << "\n";
    return true;
}

static bool cmd_exit(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("exit takes no arguments");
    if(ctx.env_stack.size() <= 1){
        *ctx.out << cmd_paint(ctx, "\033[36m", "Exiting environment.") << "\n";
        return false;
    }
    pop_mission_recorded(ctx);
    *ctx.out << cmd_paint(ctx, "\033[33m", "Exited mission (returned to env:" + std::to_string(ctx.env_stack.size() - 1) + ").") << "\n";
    return true;
}

static bool cmd_intro(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 2 && pc.args.size() != 3)
        throw runtime_error("Usage: intro [f1] <v1_or_t1> <f2>");

    CmdTxGuard tx(ctx.env_stack);
    bool forward = (pc.args.size() == 3);
    size_t src_id = INVALID_SYM;
    string arg_str, dst_name;
    if(forward){
        src_id = require_formula_with_ast(pc.args[0]);
        arg_str = pc.args[1];
        dst_name = pc.args[2];
    }else{
        if(ctx.env_stack.size() <= 1) throw runtime_error("Backward intro cannot be used in root environment");
        src_id = ctx.env_stack.back().target;
        arg_str = pc.args[0];
        dst_name = pc.args[1];
    }
    require_unused_name(dst_name);

    size_t x = 0;
    const node* body = nullptr;
    bool is_forall = decomp_quant(ast_table[src_id].get(), sym_of("∀"), x, body);
    bool is_exists = !is_forall && decomp_quant(ast_table[src_id].get(), sym_of("∃"), x, body);
    if(!is_forall && !is_exists)
        throw runtime_error("Formula must begin with ∀ or ∃ quantifier");

    // Need existing term vs fresh variable depending on mode:
    // Forward ∀ / Backward ∃ -> instantiate with existing term t1
    // Forward ∃ / Backward ∀ -> introduce fresh variable v1 (av on forward ∃, nv on backward ∀)
    bool needs_term = (forward && is_forall) || (!forward && is_exists);
    u_pn out_ast;
    bool capture = false;

    if(needs_term){
        size_t t1_id = require_existing(arg_str);
        if(!is_term_or_term_schema(t1_id) && symbol_table[t1_id].type != stype::nv && symbol_table[t1_id].type != stype::av)
            throw runtime_error("Expected term nickname in intro: " + arg_str);
        u_pn term_ast = get_expr_ast_copy(t1_id, false);
        subst_result sr = substitute_term_for_var(body, x, term_ast.get(), 0);
        if(!forward && sr.satisfiability_changed)
            throw runtime_error("Witness term causes variable capture in backward ∃ intro");
        out_ast = std::move(sr.ast);
        capture = sr.satisfiability_changed;
    }else{
        require_unused_name(arg_str);
        stype vkind = forward ? stype::av : stype::nv;
        size_t v_id = symbol_table.size();
        symbol_map[arg_str] = v_id;
        symbol_table.emplace_back(arg_str, vkind);
        add_rule(pre_defined_map.at("V"), {v_id}, 0.0f);
        u_pn var_term = parse_tokens({v_id}, {0}, pre_defined_map.at("T"));
        out_ast = substitute_term_for_var(body, x, var_term.get(), 0).ast;
    }

    size_t f2_id = save_new_expr_symbol(dst_name, wrap_p(copy_ast(unwrap_f(out_ast.get())), "F"), true);
    bool prop_ok = false;
    size_t popped = 0;
    if(forward){
        if(is_proven_anywhere(ctx.env_stack, src_id) && !capture){
            prop_ok = true;
            popped = cascade_proven(ctx, f2_id);
        }
    }else{
        ctx.env_stack.back().target = f2_id;
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", string(forward ? "Introduced '" : "Reduced target to '") + dst_name + "'")
             << " := " << fmt_ast_msg(ctx, f2_id);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    else if(forward && capture) *ctx.out << " " << cmd_paint(ctx, "\033[33m", "(variable capture: unproven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static u_pn make_double_neg(const node* inner_p){
    size_t f_id = pre_defined_map.at("F"), neg_id = sym_of("¬");
    u_pn core = copy_ast(unwrap_p(inner_p));
    if(needs_f_parens(core.get())) core = wrap_f_paren(std::move(core));
    set_lead_sp(core.get(), 0);
    vu_pn ch1; ch1.push_back(mk_leaf(neg_id, 0)); ch1.push_back(std::move(core));
    u_pn n1 = mk_internal(find_rule_id(f_id, {neg_id, f_id}), std::move(ch1));
    vu_pn ch2; ch2.push_back(mk_leaf(neg_id, 0)); ch2.push_back(std::move(n1));
    return mk_internal(find_rule_id(f_id, {neg_id, f_id}), std::move(ch2));
}

static u_pn strip_double_neg(const node* f_ast){
    const node *c1 = nullptr, *c2 = nullptr;
    if(!decomp_unary(f_ast, sym_of("¬"), c1) || !decomp_unary(c1, sym_of("¬"), c2))
        throw runtime_error("Formula must be of the form ¬¬Φ for neg-");
    return copy_ast(unwrap_f(c2));
}

static bool cmd_neg(command_context& ctx, const parsed_command& pc, bool add_double){
    if(pc.args.size() > 2) throw runtime_error("Usage: " + pc.cmd + " [f1] [f2]");
    CmdTxGuard tx(ctx.env_stack);

    auto apply_transform = [&](const node* src){
        return add_double ? make_double_neg(src) : strip_double_neg(src);
    };

    size_t out_sym = INVALID_SYM;
    string out_label;
    bool prop_ok = false;
    size_t popped = 0;
    if(pc.args.empty()){
        if(ctx.env_stack.size() <= 1) throw runtime_error("Target in-place " + pc.cmd + " disallowed in root env");
        size_t tid = ctx.env_stack.back().target;
        check_in_place_allowed(ctx.env_stack, tid);
        u_pn next = apply_transform(ast_table[tid].get());
        replace_ast_in_place_ctx(ctx, tid, std::move(next));
        out_sym = tid;
        out_label = "Updated target '" + symbol_table[tid].name + "'";
    }else if(pc.args.size() == 2){
        size_t f1 = require_formula_with_ast(pc.args[0]);
        const vs* ln = long_names.count(f1) ? &long_names[f1] : nullptr;
        size_t f2 = save_new_expr_symbol(pc.args[1], apply_transform(ast_table[f1].get()), true, ln);
        if(is_proven_anywhere(ctx.env_stack, f1)){
            prop_ok = true;
            popped = cascade_proven(ctx, f2);
        }
        out_sym = f2;
        out_label = "Created '" + pc.args[1] + "'";
    }else{
        if(symbol_map.count(pc.args[0])){
            size_t f1 = require_formula_with_ast(pc.args[0]);
            check_in_place_allowed(ctx.env_stack, f1);
            u_pn next = apply_transform(ast_table[f1].get());
            replace_ast_in_place_ctx(ctx, f1, std::move(next));
            out_sym = f1;
            out_label = "Updated '" + pc.args[0] + "'";
        }else{
            if(ctx.env_stack.size() <= 1) throw runtime_error("Backward " + pc.cmd + " disallowed in root env");
            size_t tid = ctx.env_stack.back().target;
            size_t f2 = save_new_expr_symbol(pc.args[0], apply_transform(ast_table[tid].get()), true);
            ctx.env_stack.back().target = f2;
            out_sym = f2;
            out_label = "Updated target to '" + pc.args[0] + "'";
        }
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", out_label) << " := " << fmt_ast_msg(ctx, out_sym);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool cmd_and_or(command_context& ctx, const parsed_command& pc, bool is_and){
    if(pc.args.size() != 3) throw runtime_error("Usage: " + pc.cmd + " <f1> <f2> <f3>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    const node *l = nullptr, *r = nullptr;
    if(!decomp_bin(ast_table[f1].get(), sym_of(is_and ? "∧" : "∨"), l, r))
        throw runtime_error("Formula must be a " + string(is_and ? "conjunction" : "disjunction"));

    CmdTxGuard tx(ctx.env_stack);
    size_t f2 = save_new_expr_symbol(pc.args[1], copy_ast(unwrap_f(l)), true);
    size_t f3 = save_new_expr_symbol(pc.args[2], copy_ast(unwrap_f(r)), true);
    bool prop_ok = false;
    size_t popped = 0;
    if(is_and && is_proven_anywhere(ctx.env_stack, f1)){
        prop_ok = true;
        popped += cascade_proven(ctx, f2);
        popped += cascade_proven(ctx, f3);
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Extracted '" + pc.args[1] + "'") << " := " << fmt_ast_msg(ctx, f2)
             << cmd_paint(ctx, "\033[32m", " and '" + pc.args[2] + "'") << " := " << fmt_ast_msg(ctx, f3);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(both proven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool cmd_split(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 2) throw runtime_error("Usage: split <f1> <f2>");
    if(ctx.env_stack.size() <= 1) throw runtime_error("split cannot be used in root environment");
    size_t tid = ctx.env_stack.back().target;
    const node *l = nullptr, *r = nullptr;
    if(!decomp_bin(ast_table[tid].get(), sym_of("∧"), l, r))
        throw runtime_error("Active target formula must be a conjunction A ∧ B");

    CmdTxGuard tx(ctx.env_stack);
    size_t f1 = save_new_expr_symbol(pc.args[0], copy_ast(unwrap_f(l)), true);
    size_t f2 = save_new_expr_symbol(pc.args[1], copy_ast(unwrap_f(r)), true);
    ctx.env_stack.back().target = f1;
    push_mission_env(ctx.env_stack, f2, f2);
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[36m", "Split target: outer '" + pc.args[0] + "'") << " := " << fmt_ast_msg(ctx, f1)
             << cmd_paint(ctx, "\033[36m", ", active mission '" + pc.args[1] + "'") << " := " << fmt_ast_msg(ctx, f2) << "\n";
    return true;
}

static bool cmd_iff(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 2) throw runtime_error("Usage: iff <f1> <f2>");
    if(ctx.env_stack.size() <= 1) throw runtime_error("iff cannot be used in root environment");
    size_t tid = ctx.env_stack.back().target;
    const node *l = nullptr, *r = nullptr;
    if(!decomp_bin(ast_table[tid].get(), sym_of("⇔"), l, r))
        throw runtime_error("Active target formula must be a biconditional A ⇔ B");

    CmdTxGuard tx(ctx.env_stack);
    size_t f1 = save_new_expr_symbol(pc.args[0], make_bin_formula(l, "⇒", r), true);
    size_t f2 = save_new_expr_symbol(pc.args[1], make_bin_formula(r, "⇒", l), true);
    ctx.env_stack.back().target = f1;
    push_mission_env(ctx.env_stack, f2, f2);
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[36m", "Split equivalence: outer '" + pc.args[0] + "'") << " := " << fmt_ast_msg(ctx, f1)
             << cmd_paint(ctx, "\033[36m", ", active mission '" + pc.args[1] + "'") << " := " << fmt_ast_msg(ctx, f2) << "\n";
    return true;
}

static bool cmd_left_right(command_context& ctx, const parsed_command& pc, bool pick_left){
    if(pc.args.size() != 1) throw runtime_error("Usage: " + pc.cmd + " <new_target>");
    if(ctx.env_stack.size() <= 1) throw runtime_error(pc.cmd + " cannot be used in root environment");
    size_t tid = ctx.env_stack.back().target;
    const node *l = nullptr, *r = nullptr;
    if(!decomp_bin(ast_table[tid].get(), sym_of("∨"), l, r))
        throw runtime_error("Active target formula must be a disjunction A ∨ B");

    CmdTxGuard tx(ctx.env_stack);
    size_t sub_id = save_new_expr_symbol(pc.args[0], copy_ast(unwrap_f(pick_left ? l : r)), true);
    ctx.env_stack.back().target = sub_id;
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[36m", "Selected " + pc.cmd + " branch target '" + pc.args[0] + "'")
             << " := " << fmt_ast_msg(ctx, sub_id) << "\n";
    return true;
}

static bool cmd_imply(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 2) throw runtime_error("Usage: imply <f1> <f2>");
    if(ctx.env_stack.size() <= 1) throw runtime_error("imply cannot be used in root environment");
    size_t tid = ctx.env_stack.back().target;
    const node *l = nullptr, *r = nullptr;
    if(!decomp_bin(ast_table[tid].get(), sym_of("⇒"), l, r))
        throw runtime_error("Active target formula must be an implication A ⇒ B");

    CmdTxGuard tx(ctx.env_stack);
    size_t f1 = save_new_expr_symbol(pc.args[0], copy_ast(unwrap_f(l)), true);
    size_t f2 = save_new_expr_symbol(pc.args[1], copy_ast(unwrap_f(r)), true);
    ctx.env_stack.back().proven.insert(f1);
    var_summary vs = analyze_variables(ast_table[f1].get());
    for(size_t v:vs.explicit_free) ctx.env_stack.back().assumed_vars.insert(v);
    for(size_t v:vs.implicit_free) ctx.env_stack.back().assumed_vars.insert(v);
    ctx.env_stack.back().target = f2;
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Assumed '" + pc.args[0] + "'") << " := " << fmt_ast_msg(ctx, f1)
             << cmd_paint(ctx, "\033[36m", "; target '" + pc.args[1] + "'") << " := " << fmt_ast_msg(ctx, f2) << "\n";
    return true;
}

static bool cmd_df(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 1) throw runtime_error("Usage: df <f1>");
    size_t f1 = require_formula_with_ast(pc.args[0]);
    vector<size_t> frames;
    for(size_t i=0; i<ctx.env_stack.size(); ++i){
        if(ctx.env_stack[i].proven.count(f1)) frames.push_back(i);
    }
    size_t n_unproved = frames.size();
    if(!frames.empty() && ctx.active_destroyed_sink){
        RecycleRecord rec;
        rec.kind = RecycleKind::ErasedProven;
        rec.sym_id = f1;
        rec.frame_indices = std::move(frames);
        ctx.active_destroyed_sink->push_back(std::move(rec));
    }
    unprove_everywhere(ctx.env_stack, f1);
    *ctx.out << cmd_paint(ctx, "\033[33m",
                          "Removed proven mark from '" + pc.args[0] + "' in " + std::to_string(n_unproved) + " environment(s).")
             << "\n";
    return true;
}

static SavedSymbolEntry capture_single_symbol(size_t sid){
    SavedSymbolEntry se;
    se.sym_id = sid;
    se.name = symbol_table[sid].name;
    se.type = symbol_table[sid].type;
    if(auto rit = symbol_to_rule.find(sid); rit != symbol_to_rule.end()){
        se.has_rule = true;
        se.rule_id = rit->second;
    }
    if(auto cit = cr_patterns.find(sid); cit != cr_patterns.end()){
        se.has_cr = true;
        se.cr_pat = cit->second;
    }
    if(auto rmit = raw_macro_defs.find(sid); rmit != raw_macro_defs.end()){
        se.has_raw = true;
        se.raw_def = rmit->second;
    }
    if(auto lit = long_names.find(sid); lit != long_names.end()){
        se.has_long = true;
        se.long_name = lit->second;
    }
    if(auto ait = ast_table.find(sid); ait != ast_table.end() && ait->second){
        se.ast = copy_ast(ait->second.get());
    }
    if(auto vit = var_table.find(sid); vit != var_table.end()){
        se.has_var = true;
        se.var_sum = vit->second;
    }
    return se;
}

static SavedRuleEntry capture_single_rule(size_t rid){
    SavedRuleEntry re;
    re.rule_id = rid;
    re.lhs = rule_table[rid]->first.LHS;
    re.rhs = rule_table[rid]->first.RHS;
    re.priority = rule_table[rid]->first.priority;
    if(auto sit = rule_slot_placeholders.find(rid); sit != rule_slot_placeholders.end()){
        re.has_slots = true;
        re.slots = sit->second;
    }
    if(auto rit = rule_to_symbol.find(rid); rit != rule_to_symbol.end()){
        re.has_rev_sym = true;
        re.rev_sym = rit->second;
    }
    return re;
}

static bool cmd_do(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 1) throw runtime_error("Usage: do <symbol_name>");
    auto it = symbol_map.find(pc.args[0]);
    if(it == symbol_map.end()) throw runtime_error("Unknown symbol: " + pc.args[0]);
    size_t sid = it->second;
    if(sid >= symbol_table.size() || symbol_table[sid].name.empty())
        throw runtime_error("Symbol '" + pc.args[0] + "' has already been deleted");
    if(!ctx.env_stack.empty() && sid < ctx.env_stack[0].symbol_start)
        throw runtime_error("Cannot delete predefined symbol '" + pc.args[0] + "'");

    for(size_t ei = 0; ei < ctx.env_stack.size(); ++ei){
        const environment& e = ctx.env_stack[ei];
        if(e.assumed_vars.count(sid))
            throw runtime_error("Cannot delete assumed variable '" + pc.args[0] + "'");
        if(e.target == sid)
            throw runtime_error("Cannot delete mission target formula '" + pc.args[0] + "'");
        if(e.parent_prove == sid)
            throw runtime_error("Cannot delete mission parent formula '" + pc.args[0] + "'");
    }

    DependencyInfo deps = compute_dependency_info();
    size_t obj_deps = deps.sym_dep[sid];
    size_t rule_deps = 0;
    for(size_t rid:deps.sym_rules[sid]){
        if(rid < deps.rule_dep.size()) rule_deps += deps.rule_dep[rid];
    }
    if(obj_deps + rule_deps > 0){
        throw runtime_error("Cannot delete '" + pc.args[0] + "': object dependency count = " +
                            std::to_string(obj_deps) + ", production rule dependency count = " +
                            std::to_string(rule_deps));
    }

    const unordered_set<size_t>& del_rule_set = deps.sym_rules[sid];
    vector<size_t> del_rule_ids(del_rule_set.begin(), del_rule_set.end());
    std::sort(del_rule_ids.begin(), del_rule_ids.end());

    // Find user-created stype::ot signature tokens orphaned solely by deleting these rules.
    size_t builtin_sym_end = ctx.env_stack.empty() ? 0 : ctx.env_stack[0].symbol_start;
    unordered_set<size_t> orphan_ots;
    for(size_t rid:del_rule_ids){
        if(rid >= rule_table.size() || rule_table[rid] == rule_map.end()) continue;
        for(size_t tok:rule_table[rid]->first.RHS){
            if(tok < builtin_sym_end || tok == sid || tok >= symbol_table.size()) continue;
            if(symbol_table[tok].name.empty() || symbol_table[tok].type != stype::ot) continue;
            if(deps.sym_dep[tok] != 0) continue;
            bool only_in_deleted = true;
            for(size_t r2:deps.sym_rules[tok]){
                if(!del_rule_set.count(r2)){ only_in_deleted = false; break; }
            }
            if(only_in_deleted) orphan_ots.insert(tok);
        }
    }

    RecycleRecord rec;
    rec.kind = RecycleKind::DeletedObject;
    rec.del_symbols.push_back(capture_single_symbol(sid));
    for(size_t ot_id:orphan_ots) rec.del_symbols.push_back(capture_single_symbol(ot_id));
    for(size_t rid:del_rule_ids) rec.del_rules.push_back(capture_single_rule(rid));

    rec.del_proven_sym = sid;
    for(size_t ei = 0; ei < ctx.env_stack.size(); ++ei){
        if(ctx.env_stack[ei].proven.erase(sid)) rec.del_proven_frames.push_back(ei);
    }

    for(const auto& se:rec.del_symbols){
        size_t s = se.sym_id;
        if(s >= 6) symbol_map.erase(symbol_table[s].name);
        symbol_to_rule.erase(s);
        cr_patterns.erase(s);
        raw_macro_defs.erase(s);
        long_names.erase(s);
        ast_table.erase(s);
        var_table.erase(s);
        symbol_table[s].name.clear();
    }
    for(const auto& re:rec.del_rules){
        size_t r = re.rule_id;
        if(r < rule_table.size() && rule_table[r] != rule_map.end()){
            rule_map.erase(rule_table[r]);
            rule_table[r] = rule_map.end();
        }
        rule_slot_placeholders.erase(r);
        rule_to_symbol.erase(r);
    }

    size_t n_rules_del = rec.del_rules.size();
    if(ctx.active_destroyed_sink) ctx.active_destroyed_sink->push_back(std::move(rec));

    *ctx.out << cmd_paint(ctx, "\033[33m",
                          "Deleted '" + pc.args[0] + "' and " + std::to_string(n_rules_del) + " production rule(s).")
             << "\n";
    return true;
}

static bool cmd_reorganise(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("Usage: reorganise");
    compact_tables_reorganise(ctx.env_stack);
    ctx.perm_bin.clear();
    ctx.temp_bin.clear();
    if(!ctx.perm_bin.swap_file_path.empty()){
        std::error_code ec;
        if(std::filesystem::exists(ctx.perm_bin.swap_file_path, ec))
            std::filesystem::remove(ctx.perm_bin.swap_file_path, ec);
    }
    ctx.undo_history.clear();
    ctx.history_cursor = 0;
    *ctx.out << cmd_paint(ctx, "\033[32m",
                          "Reorganised symbol and rule tables; cleared recycle bins, swap files, and undo history.")
             << "\n";
    return true;
}

static bool env_stack_changed(const vector<EnvMetaSnapshot>& pre, const ve& post){
    if(pre.size() != post.size()) return true;
    for(size_t i=0; i<pre.size(); ++i){
        const auto& a = pre[i];
        const auto& b = post[i];
        if(a.symbol_start != b.symbol_start || a.rule_start != b.rule_start ||
           a.target != b.target || a.parent_prove != b.parent_prove ||
           a.proven != b.proven || a.assumed_vars != b.assumed_vars)
            return true;
    }
    return false;
}

static bool is_known_axiom_name(const string& s){
    static const unordered_set<string> axs = {
        "E1", "E2", "E3", "Q1", "Q2",
        "extension", "regularity", "specification",
        "pairing", "union", "power", "infinity", "replacement", "choice",
        "PA1", "PA2", "PA_ind"
    };
    return axs.count(s) > 0;
}

static bool is_known_rule_name(const string& s){
    static const unordered_set<string> rls = {"QR1", "QR2", "PC", "PC1", "PC2"};
    return rls.count(s) > 0;
}

static bool cmd_apply(command_context& ctx, const parsed_command& pc){
    if(ctx.env_stack.size() <= 1) throw runtime_error("apply cannot be used in root environment");
    if(pc.args.empty()) throw runtime_error("Usage: apply <axiom_or_rule> [p1 ... pn]");
    size_t tid = ctx.env_stack.back().target;
    if(tid == INVALID_SYM || !ast_table.count(tid))
        throw runtime_error("Active mission has no valid target formula");

    const string& op = pc.args[0];
    const string& tname = symbol_table[tid].name;
    if(is_known_axiom_name(op)){
        if(pc.args.size() != 1) throw runtime_error("Axiom apply takes no premise arguments");
        try_prove_by_axiom(ctx, tid, tname, op);
        return true;
    }
    if(is_known_rule_name(op)){
        vs prems(pc.args.begin() + 1, pc.args.end());
        try_prove_by_rule(ctx, tid, tname, op, prems);
        return true;
    }
    if(op == "search"){
        if(pc.args.size() > 3) throw runtime_error("Usage: apply search [time_limit_sec] [space_limit]");
        double time_lim = 5.0;
        size_t space_lim = 2500;
        if(pc.args.size() >= 2 && !parse_pos_double(pc.args[1], time_lim))
            throw runtime_error("Expected positive numeric time_limit_sec in apply search: " + pc.args[1]);
        if(pc.args.size() >= 3 && !parse_pos_int(pc.args[2], space_lim))
            throw runtime_error("Expected positive integer space_limit in apply search: " + pc.args[2]);
        try_prove_by_search(ctx, tid, tname, time_lim, space_lim);
        return true;
    }
    throw runtime_error("Unknown axiom or inference rule: " + op);
}

static bool cmd_apply2(command_context& ctx, const parsed_command& pc){
    if(ctx.env_stack.size() <= 1) throw runtime_error("apply2 cannot be used in root environment");
    if(pc.args.size() != 2 && pc.args.size() != 3)
        throw runtime_error("Usage: apply2 <QR1|QR2> <new_target> [fresh_var]");

    const string& op = pc.args[0];
    if(op != "QR1" && op != "QR2")
        throw runtime_error("apply2 supports only QR1 or QR2 (got '" + op + "')");
    check_rule_unlocked(ctx, op);

    size_t tid = ctx.env_stack.back().target;
    if(tid == INVALID_SYM || !ast_table.count(tid))
        throw runtime_error("Active mission has no valid target formula");

    const node *imp_l = nullptr, *imp_r = nullptr;
    if(!decomp_bin(ast_table[tid].get(), sym_of("⇒"), imp_l, imp_r))
        throw runtime_error("Active target must be an implication for apply2 " + op);

    bool is_qr1 = (op == "QR1");
    const node* fixed = is_qr1 ? imp_l : imp_r;
    const node* quant_sub = is_qr1 ? imp_r : imp_l;
    size_t x = 0;
    const node* qbody = nullptr;
    if(!decomp_quant(quant_sub, sym_of(is_qr1 ? "∀" : "∃"), x, qbody))
        throw runtime_error(is_qr1 ? "Target for apply2 QR1 must be Φ ⇒ ∀x Ψ(x)"
                                   : "Target for apply2 QR2 must be (∃x Ψ(x)) ⇒ Φ");

    CmdTxGuard tx(ctx.env_stack);
    require_unused_name(pc.args[1]);

    const unordered_set<size_t>& assumed = ctx.env_stack.back().assumed_vars;
    size_t y = INVALID_SYM;
    u_pn body_inst;

    auto var_free_in = [](size_t v, const node* root){
        var_summary vs = analyze_variables(root);
        return vs.explicit_free.count(v) > 0 || vs.implicit_free.count(v) > 0;
    };

    if(pc.args.size() == 2){
        if(symbol_table[x].type != stype::nv || assumed.count(x))
            throw runtime_error("Bound variable '" + symbol_table[x].name +
                                "' is assumed; provide a fresh natural variable [fresh_var]");
        if(var_free_in(x, fixed))
            throw runtime_error("Bound variable '" + symbol_table[x].name +
                                "' occurs free on fixed side of implication; provide [fresh_var]");
        if(var_free_in(x, quant_sub))
            throw runtime_error("Bound variable '" + symbol_table[x].name +
                                "' occurs implicitly free in quantified formula; provide [fresh_var]");
        y = x;
        body_inst = copy_ast(unwrap_f(qbody));
    }else{
        const string& vname = pc.args[2];
        if(auto vit = symbol_map.find(vname); vit != symbol_map.end()){
            y = vit->second;
            if(symbol_table[y].type != stype::nv)
                throw runtime_error("apply2 witness variable must be a natural variable: " + vname);
        }else{
            require_unused_name(vname);
            y = symbol_table.size();
            symbol_map[vname] = y;
            symbol_table.emplace_back(vname, stype::nv);
            add_rule(pre_defined_map.at("V"), {y}, 0.0f);
        }
        if(assumed.count(y))
            throw runtime_error("Variable '" + vname + "' is assumed in active environment");
        if(var_free_in(y, fixed) || var_free_in(y, quant_sub))
            throw runtime_error("Variable '" + vname + "' occurs free in active target formula");
        u_pn vterm = parse_tokens({y}, {0}, pre_defined_map.at("T"));
        subst_result sr = substitute_term_for_var(qbody, x, vterm.get(), 0);
        if(sr.satisfiability_changed)
            throw runtime_error("Variable '" + vname + "' would be captured in quantifier body");
        body_inst = copy_ast(unwrap_f(sr.ast.get()));
    }

    u_pn prem_ast = is_qr1 ? make_bin_formula(fixed, "⇒", body_inst.get())
                           : make_bin_formula(body_inst.get(), "⇒", fixed);
    size_t f1_id = save_new_expr_symbol(pc.args[1], std::move(prem_ast), true);
    ctx.env_stack.back().target = f1_id;
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[36m", "Reduced target via " + op + " to '" + pc.args[1] + "'")
             << " := " << fmt_ast_msg(ctx, f1_id) << "\n";
    return true;
}

static bool cmd_apply3(command_context& ctx, const parsed_command& pc){
    if(ctx.env_stack.size() <= 1) throw runtime_error("apply3 cannot be used in root environment");
    if(pc.args.size() != 2) throw runtime_error("Usage: apply3 <proven_implication> <new_target>");

    size_t imp_id = require_formula_with_ast(pc.args[0]);
    if(!is_proven_anywhere(ctx.env_stack, imp_id))
        throw runtime_error("Implication must already be proven: " + pc.args[0]);

    const node *psi = nullptr, *phi = nullptr;
    if(!decomp_bin(ast_table[imp_id].get(), sym_of("⇒"), psi, phi))
        throw runtime_error("Theorem must be an implication Ψ ⇒ Φ: " + pc.args[0]);

    size_t tid = ctx.env_stack.back().target;
    if(tid == INVALID_SYM || !ast_table.count(tid))
        throw runtime_error("Active mission has no valid target formula");
    if(!ast_equals(unwrap_f(phi), unwrap_f(ast_table[tid].get()), true))
        throw runtime_error("Consequent of '" + pc.args[0] + "' does not match active mission target");

    CmdTxGuard tx(ctx.env_stack);
    size_t new_id = save_new_expr_symbol(pc.args[1], copy_ast(unwrap_f(psi)), true);
    ctx.env_stack.back().target = new_id;
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[36m", "Reduced target via apply3 to '" + pc.args[1] + "'")
             << " := " << fmt_ast_msg(ctx, new_id) << "\n";
    return true;
}

static bool cmd_is(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 4 && pc.args.size() != 5)
        throw runtime_error("Usage: is <src> [n] <schema> <concrete> <dst>");

    bool is_f = false;
    size_t src_id = require_term_or_formula_ast(pc.args[0], is_f);
    size_t n = 0;
    size_t idx = 1;
    if(pc.args.size() == 5){
        if(!parse_pos_int(pc.args[1], n)) throw runtime_error("Expected positive integer occurrence n");
        idx = 2;
    }

    size_t schema_id = require_existing(pc.args[idx]);
    size_t concrete_id = require_existing(pc.args[idx + 1]);
    const string& dst_name = pc.args[idx + 2];

    if(!is_schema_type(symbol_table[schema_id].type))
        throw runtime_error("Object is not a schema: " + pc.args[idx]);
    if(!are_names_similar(schema_id, concrete_id))
        throw runtime_error("Concrete object does not match schema signature: " + pc.args[idx + 1]);

    CmdTxGuard tx(ctx.env_stack);
    u_pn src_ast = get_expr_ast_copy(src_id, is_f);
    subst_result res = instantiate_schema_nth(src_ast.get(), schema_id, concrete_id, n);
    const vs* ln = long_names.count(src_id) ? &long_names[src_id] : nullptr;
    size_t new_id = save_new_expr_symbol(dst_name, std::move(res.ast), is_f, ln);
    bool prop_ok = false;
    size_t popped = 0;
    if(is_f && is_proven_anywhere(ctx.env_stack, src_id) && !res.satisfiability_changed){
        prop_ok = true;
        popped = cascade_proven(ctx, new_id);
    }
    tx.commit();
    *ctx.out << cmd_paint(ctx, "\033[32m", "Instantiated schema into '" + dst_name + "'")
             << " := " << fmt_ast_msg(ctx, new_id);
    if(prop_ok) *ctx.out << " " << cmd_paint(ctx, "\033[1;32m", "(proven)");
    else if(res.satisfiability_changed) *ctx.out << " " << cmd_paint(ctx, "\033[33m", "(variable capture: unproven)");
    *ctx.out << "\n";
    if(popped) *ctx.out << cmd_paint(ctx, "\033[36m", "Closed " + std::to_string(popped) + " mission(s).") << "\n";
    return true;
}

static bool cmd_print(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 1) throw runtime_error("Usage: print <t1/f1>");
    size_t id = require_existing(pc.args[0]);
    stype t = symbol_table[id].type;
    if(!is_function_like(t) && !is_relation_like(t) && t != stype::c && t != stype::nv && t != stype::av)
        throw runtime_error("Cannot print object of this symbol category: " + pc.args[0]);

    if(auto it = ast_table.find(id); it != ast_table.end() && it->second){
        *ctx.out << format_tree(it->second.get(), ctx.use_color);
        return true;
    }
    if(auto rit = raw_macro_defs.find(id); rit != raw_macro_defs.end()){
        *ctx.out << symbol_table[id].name << " (unparsed repetition macro): " << format_lexed_tokens(rit->second) << "\n";
        return true;
    }
    if(auto srit = symbol_to_rule.find(id); srit != symbol_to_rule.end()){
        size_t rid = srit->second;
        const production_rule& pr = rule_table[rid]->first;
        auto in = std::make_unique<Internal>();
        in->rule_id = rid;
        for(size_t r_sym:pr.RHS){
            auto lf = std::make_unique<leaf>();
            lf->symbol_id = r_sym;
            lf->space = 1;
            in->children.push_back(std::move(lf));
        }
        *ctx.out << format_tree(in.get(), ctx.use_color);
        return true;
    }
    auto lf = std::make_unique<leaf>();
    lf->symbol_id = id;
    *ctx.out << format_tree(lf.get(), ctx.use_color);
    return true;
}

static const node* follow_ast_path(const node* root, const vs_t& path){
    const node* cur = root;
    for(size_t idx:path){
        const auto* in = dynamic_cast<const Internal*>(cur);
        if(!in || idx >= in->children.size()) return nullptr;
        cur = in->children[idx].get();
    }
    return cur;
}

static bool extract_binder_var_occ(const Internal* in, size_t& out_var){
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op) return false;
    size_t sid = op->symbol_id;
    if(sid != sym_of("∀") && sid != sym_of("∃") && sid != sym_of("ε") && sid != sym_of("ι")) return false;
    const node* vc = in->children[1].get();
    while(const auto* vin = dynamic_cast<const Internal*>(vc)){
        if(vin->children.size() != 1) return false;
        vc = vin->children[0].get();
    }
    const auto* vlf = dynamic_cast<const leaf*>(vc);
    if(!vlf) return false;
    out_var = vlf->symbol_id;
    return true;
}

static void collect_var_occ_paths(const node* n, size_t target_v, int mode, unordered_map<size_t, size_t>& binders,
                                  vs_t& path, vector<vs_t>& out_paths){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(lf->symbol_id == target_v){
            bool is_b = binders.count(target_v) > 0;
            if((mode == 0 && !is_b) || (mode == 2 && !is_b)) out_paths.push_back(path);
        }
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    size_t bv = INVALID_SYM;
    bool is_bnode = extract_binder_var_occ(in, bv);
    if(is_bnode && bv == target_v && (mode == 1 || mode == 2)) out_paths.push_back(path);
    if(is_bnode) ++binders[bv];
    for(size_t i=0; i<in->children.size(); ++i){
        if(is_bnode && i == 1) continue;
        path.push_back(i);
        collect_var_occ_paths(in->children[i].get(), target_v, mode, binders, path, out_paths);
        path.pop_back();
    }
    if(is_bnode && --binders[bv] == 0) binders.erase(bv);
}

static string format_occ_highlighted(const node* n, const map<vs_t, size_t>& path_idx, vs_t& cur_path,
                                     bool use_color, bool& need_space){
    auto it = path_idx.find(cur_path);
    string out;
    if(it != path_idx.end()){
        if(need_space){ out += ' '; need_space = false; }
        if(use_color) out += "\033[1;33m";
        out += "[" + std::to_string(it->second) + ": ";
        if(use_color) out += "\033[0m";
        out += pretty_print_colored(n, use_color);
        if(use_color) out += "\033[1;33m";
        out += "]";
        if(use_color) out += "\033[0m";
        need_space = true;
        return out;
    }
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(need_space && lf->symbol_id != sym_of(")")) out += ' ';
        else if(lf->space > 0 && !out.empty()) out += ' ';
        out += symbol_table[lf->symbol_id].name;
        need_space = (lf->symbol_id != sym_of("("));
        return out;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    for(size_t i=0; i<in->children.size(); ++i){
        cur_path.push_back(i);
        out += format_occ_highlighted(in->children[i].get(), path_idx, cur_path, use_color, need_space);
        cur_path.pop_back();
    }
    return out;
}

static bool cmd_occ(command_context& ctx, const parsed_command& pc){
    if(pc.args.empty())
        throw runtime_error("Usage: occ <fold|is|st|cb|ca|simp_l|simp_r> ...");
    const string& sub = pc.args[0];
    const node* src_ast = nullptr;
    vector<vs_t> paths;

    if(sub == "fold"){
        if(pc.args.size() != 2 && pc.args.size() != 3)
            throw runtime_error("Usage: occ fold <macro> [<src>]");
        size_t macro_id = require_existing(pc.args[1]);
        if(pc.args.size() == 2){
            if(ctx.env_stack.size() <= 1 || ctx.env_stack.back().target == INVALID_SYM)
                throw runtime_error("occ fold without <src> requires an active mission target");
            src_ast = ast_table.at(ctx.env_stack.back().target).get();
        }else{
            bool is_f = false;
            size_t sid = require_term_or_formula_ast(pc.args[2], is_f);
            src_ast = ast_table.at(sid).get();
        }
        vector<expansion_match> ms = find_macro_occurrences(src_ast, macro_id);
        for(const auto& m:ms) paths.push_back(m.path);
    }else if(sub == "is"){
        if(pc.args.size() != 3) throw runtime_error("Usage: occ is <src> <schema>");
        bool is_f = false;
        size_t sid = require_term_or_formula_ast(pc.args[1], is_f);
        size_t sch = require_existing(pc.args[2]);
        if(!is_schema_type(symbol_table[sch].type))
            throw runtime_error("Object is not a schema: " + pc.args[2]);
        src_ast = ast_table.at(sid).get();
        for(const auto& o:find_macro_occurrences(src_ast, sch)) paths.push_back(o.path);
    }else if(sub == "st" || sub == "cb" || sub == "ca"){
        if(pc.args.size() != 3) throw runtime_error("Usage: occ " + sub + " <var> <src>");
        size_t vid = require_existing(pc.args[1]);
        stype vt = symbol_table[vid].type;
        if(vt != stype::nv && vt != stype::av)
            throw runtime_error("Expected variable: " + pc.args[1]);
        bool is_f = false;
        size_t sid = require_term_or_formula_ast(pc.args[2], is_f);
        src_ast = ast_table.at(sid).get();
        var_summary vs = analyze_variables(src_ast);
        if(sub == "st" && vs.implicit_free.count(vid))
            throw runtime_error("Variable is implicitly free in expression");
        if(sub == "cb" && vs.implicit_bound.count(vid))
            throw runtime_error("Variable is implicitly bound in expression");
        if(sub == "ca" && (vs.implicit_free.count(vid) || vs.implicit_bound.count(vid)))
            throw runtime_error("Variable appears implicitly in expression");
        int mode = (sub == "st") ? 0 : (sub == "cb" ? 1 : 2);
        unordered_map<size_t, size_t> binders;
        vs_t cur;
        collect_var_occ_paths(src_ast, vid, mode, binders, cur, paths);
    }else if(sub == "simp_l" || sub == "simp_r"){
        if(pc.args.size() != 3) throw runtime_error("Usage: occ " + sub + " <eq_or_iff> <src>");
        size_t f1 = require_formula_with_ast(pc.args[1]);
        if(!is_proven_anywhere(ctx.env_stack, f1))
            throw runtime_error("Simplification rule must already be proven: " + pc.args[1]);
        const node *lhs = nullptr, *rhs = nullptr;
        if(!decomp_bin(ast_table[f1].get(), sym_of("="), lhs, rhs) &&
           !decomp_bin(ast_table[f1].get(), sym_of("⇔"), lhs, rhs))
            throw runtime_error("Formula must be of the form t4 = t5 or f4 ⇔ f5");
        bool is_f = false;
        size_t sid = require_term_or_formula_ast(pc.args[2], is_f);
        src_ast = ast_table.at(sid).get();
        const node* needle = (sub == "simp_l") ? lhs : rhs;
        for(const auto& o:find_occurrences(src_ast, needle, false)) paths.push_back(o.path);
    }else{
        throw runtime_error("Unknown occ subcommand '" + sub + "' (expected fold, is, st, cb, ca, simp_l, simp_r)");
    }

    if(paths.empty()){
        *ctx.out << "No matching occurrences found.\n";
        return true;
    }

    map<vs_t, size_t> path_idx;
    for(size_t i=0; i<paths.size(); ++i) path_idx[paths[i]] = i + 1;

    vs_t cur_path;
    bool need_sp = false;
    *ctx.out << format_occ_highlighted(src_ast, path_idx, cur_path, ctx.use_color, need_sp) << "\n";
    *ctx.out << "Found " << paths.size() << " occurrence(s):\n";
    for(size_t i=0; i<paths.size(); ++i){
        const node* sub_n = follow_ast_path(src_ast, paths[i]);
        *ctx.out << "  [" << (i + 1) << "] " << (sub_n ? pretty_print_colored(sub_n, ctx.use_color) : "") << "\n";
    }
    return true;
}

static string color_tokens_by_parens(const vs& toks, bool use_color){
    static const char* PALETTE[] = {"\033[36m", "\033[33m", "\033[32m", "\033[35m", "\033[34m", "\033[91m"};
    string out;
    size_t depth = 0;
    for(size_t i=0; i<toks.size(); ++i){
        if(i > 0 && toks[i] != ")") out += ' ';
        if(toks[i] == ")" && depth > 0) --depth;
        if(use_color) out += PALETTE[depth % 6];
        out += toks[i];
        if(toks[i] == "(") ++depth;
    }
    if(use_color && !out.empty()) out += "\033[0m";
    return out;
}

static vs get_display_name_tokens(size_t sid){
    if(auto lit = long_names.find(sid); lit != long_names.end()) return lit->second;
    if(auto srit = symbol_to_rule.find(sid); srit != symbol_to_rule.end()){
        size_t rid = srit->second;
        const production_rule& pr = rule_table[rid]->first;
        const vs_t& slots = rule_slot_placeholders.count(rid) ? rule_slot_placeholders.at(rid) : vs_t{};
        vs out;
        for(size_t i=0; i<pr.RHS.size(); ++i){
            size_t sym = (i < slots.size() && slots[i] != INVALID_SYM) ? slots[i] : pr.RHS[i];
            out.push_back(symbol_table[sym].name);
        }
        return out;
    }
    return {symbol_table[sid].name};
}

static bool cmd_state(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("state takes no arguments");

    struct CatSpec{ string heading; stype type; bool want_long; bool match_long; };
    const vector<CatSpec> specs = {
        {"Constants", stype::c, false, false},
        {"Natural Variables", stype::nv, false, false},
        {"Assumed Variables", stype::av, false, false},
        {"Variable Placeholders", stype::pv, false, false},
        {"Term Placeholders", stype::pt, false, false},
        {"Non-Var Term Placeholders", stype::pu, false, false},
        {"Formula Placeholders", stype::pf, false, false},
        {"Distinct Variable Placeholders", stype::dv, false, false},
        {"Distinct Term Placeholders", stype::dt, false, false},
        {"Distinct Non-Var Term Placeholders", stype::du, false, false},
        {"Distinct Formula Placeholders", stype::df, false, false},
        {"Repetition Placeholders", stype::R, false, false},
        {"Short Terms", stype::tm, false, true},
        {"Long Terms", stype::tm, true, true},
        {"Short Term Schemas", stype::ts, false, true},
        {"Long Term Schemas", stype::ts, true, true},
        {"Short Function Macros", stype::fm, false, true},
        {"Long Function Macros", stype::fm, true, true},
        {"Short Function Schemas", stype::fs, false, true},
        {"Long Function Schemas", stype::fs, true, true},
        {"Short Formulas", stype::fo, false, true},
        {"Long Formulas", stype::fo, true, true},
        {"Short Formula Schemas", stype::fos, false, true},
        {"Long Formula Schemas", stype::fos, true, true},
        {"Short Relation Macros", stype::rm, false, true},
        {"Long Relation Macros", stype::rm, true, true},
        {"Short Relation Schemas", stype::rs, false, true},
        {"Long Relation Schemas", stype::rs, true, true},
    };

    auto red = [&](const string& s){ return ctx.use_color ? ("\033[31m" + s + "\033[0m") : s; };
    auto orange = [&](const string& s){ return ctx.use_color ? ("\033[38;5;208m" + s + "\033[0m") : s; };
    auto black = [&](const string& s){ return ctx.use_color ? ("\033[30m" + s + "\033[0m") : s; };

    for(size_t ei = 0; ei < ctx.env_stack.size(); ++ei){
        const environment& env = ctx.env_stack[ei];
        size_t sym_begin = env.symbol_start;
        size_t sym_end = (ei + 1 < ctx.env_stack.size()) ? ctx.env_stack[ei + 1].symbol_start : symbol_table.size();

        string header = "Environment " + std::to_string(ei);
        if(ei == 0) header += " (root)";
        else if(env.target != INVALID_SYM) header += " (target: " + symbol_table[env.target].name + ")";
        *ctx.out << red(header) << "\n";

        for(const CatSpec& cs:specs){
            vs_t ids;
            for(size_t sid = sym_begin; sid < sym_end; ++sid){
                if(symbol_table[sid].name.empty() || symbol_table[sid].type != cs.type) continue;
                bool is_l = long_names.count(sid) > 0;
                if(cs.match_long && is_l != cs.want_long) continue;
                ids.push_back(sid);
            }
            if(ids.empty()) continue;

            *ctx.out << "  " << orange(cs.heading) << "\n";
            for(size_t sid:ids){
                *ctx.out << "    " << black(symbol_table[sid].name);
                vs name_toks = get_display_name_tokens(sid);
                bool show_name = long_names.count(sid) > 0 || name_toks.size() != 1 || name_toks[0] != symbol_table[sid].name;
                if(show_name) *ctx.out << " \"" << color_tokens_by_parens(name_toks, ctx.use_color) << "\"";

                if(auto ait = ast_table.find(sid); ait != ast_table.end() && ait->second){
                    *ctx.out << " := " << pretty_print_colored(ait->second.get(), ctx.use_color);
                }else if(auto rmit = raw_macro_defs.find(sid); rmit != raw_macro_defs.end()){
                    vs dt;
                    for(const auto& p:rmit->second) dt.push_back(symbol_table[p.second].name);
                    *ctx.out << " := " << color_tokens_by_parens(dt, ctx.use_color);
                }else if(auto cit = cr_patterns.find(sid); cit != cr_patterns.end()){
                    vs pt;
                    for(const auto& p:cit->second) pt.push_back(symbol_table[p.second].name);
                    *ctx.out << " := " << color_tokens_by_parens(pt, ctx.use_color);
                }
                *ctx.out << "\n";
            }
        }

        if(!env.proven.empty()){
            vs_t pids(env.proven.begin(), env.proven.end());
            std::sort(pids.begin(), pids.end());
            *ctx.out << "  " << orange("Proven Formulas") << "\n";
            for(size_t pid:pids) *ctx.out << "    " << black(symbol_table[pid].name) << "\n";
        }
        if(!env.assumed_vars.empty()){
            vs_t avs(env.assumed_vars.begin(), env.assumed_vars.end());
            std::sort(avs.begin(), avs.end());
            *ctx.out << "  " << orange("Assumed Free Variables") << "\n";
            for(size_t vid:avs) *ctx.out << "    " << black(symbol_table[vid].name) << "\n";
        }
    }
    return true;
}

static bool parse_strict_float(const string& s, float& out){
    if(s.empty()) return false;
    try{
        size_t idx = 0;
        float v = std::stof(s, &idx);
        if(idx != s.size() || !std::isfinite(v)) return false;
        out = v;
        return true;
    }catch(...){
        return false;
    }
}

static string format_rule_desc(size_t rid){
    const production_rule& pr = rule_table[rid]->first;
    string out = symbol_table[pr.LHS].name + " ->";
    for(size_t sym:pr.RHS) out += " " + symbol_table[sym].name;
    if(auto it = rule_to_symbol.find(rid); it != rule_to_symbol.end())
        out += " [" + symbol_table[it->second].name + "]";
    return out;
}

static bool cmd_priority(command_context& ctx, const parsed_command& pc){
    if(pc.args.size() != 2) throw runtime_error("Usage: priority <t1/f1> <float>");
    size_t sym_id = require_existing(pc.args[0]);
    auto srit = symbol_to_rule.find(sym_id);
    if(srit == symbol_to_rule.end())
        throw runtime_error("Symbol has no mutable production rule: " + pc.args[0]);

    float new_prio = 0.0f;
    if(!parse_strict_float(pc.args[1], new_prio))
        throw runtime_error("Invalid floating point priority: " + pc.args[1]);

    size_t start_rid = srit->second;
    if(rule_table[start_rid]->first.priority == new_prio) return true;

    struct SavedOrig{ size_t rid; production_rule orig_pr; float final_prio = 0.0f; };
    vector<SavedOrig> orig_order;
    unordered_map<size_t, size_t> rid_to_idx;
    auto record_touch = [&](size_t r){
        if(rid_to_idx.count(r)) return;
        rid_to_idx[r] = orig_order.size();
        orig_order.push_back(SavedOrig{r, rule_table[r]->first, rule_table[r]->first.priority});
    };

    bool committed = false;
    struct RollbackGuard{
        vector<SavedOrig>& origs;
        bool& done;
        ~RollbackGuard(){
            if(done || origs.empty()) return;
            for(const auto& o:origs){
                auto it = rule_table[o.rid];
                if(it != rule_map.end() && it->second == o.rid) rule_map.erase(it);
            }
            for(const auto& o:origs){
                auto [it, ins] = rule_map.insert({o.orig_pr, o.rid});
                (void)ins;
                rule_table[o.rid] = it;
            }
        }
    } guard{orig_order, committed};

    unordered_set<size_t> placed_in_chain;
    size_t cur_rid = start_rid;
    float desired = new_prio;

    while(true){
        record_touch(cur_rid);
        production_rule probe = orig_order[rid_to_idx[cur_rid]].orig_pr;
        probe.priority = desired;

        auto cit = rule_map.find(probe);
        if(cit == rule_map.end()){
            if(rule_table[cur_rid] != rule_map.end() && rule_table[cur_rid]->second == cur_rid)
                rule_map.erase(rule_table[cur_rid]);
            auto [nit, ins] = rule_map.insert({probe, cur_rid});
            (void)ins;
            rule_table[cur_rid] = nit;
            orig_order[rid_to_idx[cur_rid]].final_prio = desired;
            break;
        }

        size_t clash_rid = cit->second;
        if(clash_rid == cur_rid){
            orig_order[rid_to_idx[cur_rid]].final_prio = desired;
            break;
        }
        if(placed_in_chain.count(clash_rid))
            throw runtime_error("Priority prompt clashed with rule already updated in current chain");

        record_touch(clash_rid);
        string desc = format_rule_desc(clash_rid);
        // Move cur_rid into desired slot, temporarily detaching clash_rid before prompting for clash_rid's new priority.
        if(rule_table[cur_rid] != rule_map.end() && rule_table[cur_rid]->second == cur_rid)
            rule_map.erase(rule_table[cur_rid]);
        rule_map.erase(cit);
        rule_table[clash_rid] = rule_map.end();
        auto [nit, ins] = rule_map.insert({probe, cur_rid});
        (void)ins;
        rule_table[cur_rid] = nit;
        orig_order[rid_to_idx[cur_rid]].final_prio = desired;
        placed_in_chain.insert(cur_rid);

        float next_p = ask_priority(ctx, desc, desired);
        while(true){
            production_rule check_pr = orig_order[rid_to_idx[clash_rid]].orig_pr;
            check_pr.priority = next_p;
            auto hit = rule_map.find(check_pr);
            if(hit != rule_map.end() && placed_in_chain.count(hit->second)){
                next_p = ask_priority(ctx, desc + " (conflicts with updated chain rule)", next_p);
                continue;
            }
            break;
        }
        cur_rid = clash_rid;
        desired = next_p;
    }

    committed = true;
    if(ctx.active_destroyed_sink && !orig_order.empty()){
        RecycleRecord rec;
        rec.kind = RecycleKind::PriorityBatch;
        for(const auto& o:orig_order)
            rec.prios.push_back(PriorityDelta{o.rid, o.orig_pr.priority, o.final_prio});
        ctx.active_destroyed_sink->push_back(std::move(rec));
    }
    *ctx.out << cmd_paint(ctx, "\033[32m",
                          "Updated priority of '" + pc.args[0] + "' to " + pc.args[1] + ".")
             << "\n";
    return true;
}

static io_prompt_handler& get_io(command_context& ctx){
    static cli_io_prompt_handler default_cli;
    return ctx.io_handler ? *ctx.io_handler : default_cli;
}

static void print_file_list(command_context& ctx, const string& dir, const string& ext, const string& header){
    vector<FileInfoEntry> files = list_saved_files(dir, ext);
    *ctx.out << cmd_paint(ctx, "\033[1;36m", header + " (" + dir + "):") << "\n";
    if(files.empty()){
        *ctx.out << cmd_paint(ctx, "\033[90m", "  (empty)") << "\n";
        return;
    }
    for(size_t i=0; i<files.size(); ++i){
        *ctx.out << "  " << cmd_paint(ctx, "\033[1;33m", std::to_string(i + 1) + ".")
                 << " " << cmd_paint(ctx, "\033[1;35m", files[i].name)
                 << "  " << cmd_paint(ctx, "\033[90m", "[" + files[i].timestamp + "]") << "\n";
    }
}

static bool cmd_show(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("show takes no arguments");
    print_file_list(ctx, ctx.state_dir, ".zfcstate", "Saved program states");
    return true;
}

static bool cmd_show_h(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("show_h takes no arguments");
    print_file_list(ctx, ctx.history_dir, ".zfch", "Saved history files");
    return true;
}

static bool cmd_save(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("save takes no arguments");
    io_prompt_handler& io = get_io(ctx);
    if(!io.request_confirmation("Save current program state?")){
        *ctx.out << "Save cancelled.\n";
        return true;
    }
    while(true){
        string name = io.request_filename("Enter state file name: ");
        if(name.empty()){ *ctx.out << "Save cancelled (empty name).\n"; return true; }
        if(saved_file_exists(ctx.state_dir, name, ".zfcstate")){
            *ctx.out << "File '" << name << "' already exists.\n";
            print_file_list(ctx, ctx.state_dir, ".zfcstate", "Saved program states");
            continue;
        }
        save_state_file(ctx.state_dir, name, ctx.env_stack, ctx.undo_history, ctx.history_cursor,
                        ctx.save_history, ctx.perm_bin, ctx.temp_bin);
        *ctx.out << "Saved program state to '" << name << "'.\n";
        return true;
    }
}

static bool cmd_load(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("load takes no arguments");
    print_file_list(ctx, ctx.state_dir, ".zfcstate", "Saved program states");
    io_prompt_handler& io = get_io(ctx);
    string name = io.request_filename("Enter state file name to load: ");
    if(name.empty()){ *ctx.out << "Load cancelled.\n"; return true; }
    if(!saved_file_exists(ctx.state_dir, name, ".zfcstate"))
        throw runtime_error("State file does not exist: " + name);
    if(!io.request_confirmation("Load '" + name + "' and replace current session?")){
        *ctx.out << "Load cancelled.\n";
        return true;
    }
    load_state_file(ctx.state_dir, name, ctx.env_stack, ctx.undo_history, ctx.history_cursor,
                    ctx.save_history, ctx.perm_bin, ctx.temp_bin, true);
    *ctx.out << "Loaded program state from '" << name << "'.\n";
    return true;
}

static bool cmd_save_h(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("save_h takes no arguments");
    io_prompt_handler& io = get_io(ctx);
    if(!io.request_confirmation("Save command history?")){
        *ctx.out << "History save cancelled.\n";
        return true;
    }
    while(true){
        string name = io.request_filename("Enter history file name: ");
        if(name.empty()){ *ctx.out << "History save cancelled (empty name).\n"; return true; }
        if(saved_file_exists(ctx.history_dir, name, ".zfch")){
            *ctx.out << "History file '" << name << "' already exists.\n";
            print_file_list(ctx, ctx.history_dir, ".zfch", "Saved history files");
            continue;
        }
        write_history_file(ctx.history_dir, name, ctx.save_history);
        *ctx.out << "Saved history to '" << name << "'.\n";
        return true;
    }
}

static bool cmd_load_h(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("load_h takes no arguments");
    print_file_list(ctx, ctx.history_dir, ".zfch", "Saved history files");
    io_prompt_handler& io = get_io(ctx);
    string name = io.request_filename("Enter history file name to execute: ");
    if(name.empty()){ *ctx.out << "History load cancelled.\n"; return true; }
    vs cmds = read_history_file(ctx.history_dir, name);
    if(!io.request_confirmation("Execute " + std::to_string(cmds.size()) + " command(s) from '" + name + "'?")){
        *ctx.out << "History load cancelled.\n";
        return true;
    }
    ctx.save_history.clear();
    for(const string& c:cmds){
        if(!execute_command(ctx, c)) return false;
    }
    return true;
}

static bool cmd_undo(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("undo takes no arguments");
    undo_last_command(ctx.env_stack, ctx.undo_history, ctx.history_cursor, ctx.perm_bin, ctx.temp_bin);
    *ctx.out << "Undid last command.\n";
    return true;
}

static bool cmd_redo(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("redo takes no arguments");
    redo_next_command(ctx.env_stack, ctx.undo_history, ctx.history_cursor, ctx.perm_bin, ctx.temp_bin);
    *ctx.out << "Redid command.\n";
    return true;
}

static bool cmd_swap(command_context& ctx, const parsed_command& pc){
    size_t x = 0;
    if(pc.args.size() != 1 || !parse_pos_int(pc.args[0], x))
        throw runtime_error("Usage: swap <x>");
    swap_bottom_to_disk(ctx.perm_bin, x);
    *ctx.out << "Swapped " << x << " record(s) to disk.\n";
    return true;
}

static bool cmd_restore(command_context& ctx, const parsed_command& pc){
    size_t x = 0;
    if(pc.args.size() != 1 || !parse_pos_int(pc.args[0], x))
        throw runtime_error("Usage: restore <x>");
    restore_from_disk(ctx.perm_bin, x);
    *ctx.out << "Restored " << x << " record(s) from disk.\n";
    return true;
}

static bool cmd_hint(command_context& ctx, const parsed_command& pc){
    if(!pc.args.empty()) throw runtime_error("hint takes no arguments");
    if(!ctx.game.active) throw runtime_error("Command 'hint' is only available in game mode");
    if(ctx.game.next_hint_idx >= ctx.game.hints.size()){
        *ctx.out << cmd_paint(ctx, "\033[33m", "No more hints available.") << "\n";
        return true;
    }
    const string& h = ctx.game.hints[ctx.game.next_hint_idx];
    if(!ctx.use_color){
        *ctx.out << h << "\n";
    }else{
        string out_s = "\033[32m";
        size_t i = 0;
        while(i < h.size()){
            if(h[i] == '\''){
                size_t close = h.find('\'', i + 1);
                if(close != string::npos){
                    out_s += "\033[1;31m" + h.substr(i, close - i + 1) + "\033[0;32m";
                    i = close + 1;
                    continue;
                }
            }
            out_s += h[i++];
        }
        out_s += "\033[0m";
        *ctx.out << out_s << "\n";
    }
    ++ctx.game.next_hint_idx;
    return true;
}

static bool cmd_help(command_context& ctx, const parsed_command& pc){
    struct HelpEntry{
        string cat;
        string name;
        string syntax;
        string desc;
        string args;
        string effect;
        string example;
    };
    static const vector<HelpEntry> entries = {
        // 1. Variables & Placeholders
        {"1. Variables & Placeholders", "cv", "cv <v1> [v2 ... vn]",
         "Create one or more 1st-order natural variables in the active environment.",
         "v1..vn: unused single-token variable names.",
         "Adds NaturalVariable entries to symbol_table and V -> vi rules to rule_table.",
         "cv x y z"},
        {"1. Variables & Placeholders", "cpv", "cpv <v1> [v2 ... vn]",
         "Create regular variable placeholders for macro signatures and definitions.",
         "v1..vn: unused single-token placeholder names.",
         "Adds VariablePlaceholder entries and V -> vi grammar rules.",
         "cpv px py"},
        {"1. Variables & Placeholders", "cpt", "cpt <t1> [t2 ... tn]",
         "Create regular term placeholders matching any term (including bare variables).",
         "t1..tn: unused single-token placeholder names.",
         "Adds TermPlaceholder entries and T -> ti grammar rules.",
         "cpt t1 t2"},
        {"1. Variables & Placeholders", "cpu", "cpu <u1> [u2 ... un]",
         "Create regular non-variable term placeholders (rejects bare variable leaves).",
         "u1..un: unused single-token placeholder names.",
         "Adds NonVarTermPlaceholder entries and U -> ui grammar rules.",
         "cpu u1 u2"},
        {"1. Variables & Placeholders", "cpf", "cpf <f1> [f2 ... fn]",
         "Create regular 1st-order formula placeholders.",
         "f1..fn: unused single-token placeholder names.",
         "Adds FormulaPlaceholder entries and F -> fi grammar rules.",
         "cpf P1 P2"},
        {"1. Variables & Placeholders", "cdv", "cdv <d1> [d2 ... dn]",
         "Create distinct-per-repetition variable placeholders (allowed only inside cR patterns).",
         "d1..dn: unused single-token distinct placeholder names.",
         "Adds DistinctVariablePlaceholder entries to symbol_table (no standalone CFG rules).",
         "cdv dx"},
        {"1. Variables & Placeholders", "cdt", "cdt <d1> [d2 ... dn]",
         "Create distinct-per-repetition term placeholders (allowed only inside cR patterns).",
         "d1..dn: unused single-token distinct placeholder names.",
         "Adds DistinctTermPlaceholder entries to symbol_table.",
         "cdt dt1"},
        {"1. Variables & Placeholders", "cdu", "cdu <d1> [d2 ... dn]",
         "Create distinct-per-repetition non-variable term placeholders (only inside cR patterns).",
         "d1..dn: unused single-token distinct placeholder names.",
         "Adds DistinctNonVarTermPlaceholder entries to symbol_table.",
         "cdu du1"},
        {"1. Variables & Placeholders", "cdf", "cdf <d1> [d2 ... dn]",
         "Create distinct-per-repetition formula placeholders (only inside cR patterns).",
         "d1..dn: unused single-token distinct placeholder names.",
         "Adds DistinctFormulaPlaceholder entries to symbol_table.",
         "cdf df1"},
        {"1. Variables & Placeholders", "cR", "cR <r> <pattern>",
         "Create a repetition placeholder expanding 0 or more copies of <pattern> (may use cdv/cdt/cdu/cdf).",
         "r: unused repetition name; pattern: high-level token pattern without nested cR.",
         "Adds RepetitionPlaceholder r plus null rule r -> ε and left-recursive rule r -> r <pattern>.",
         "cR sep , dt1"},

        // 2. Macros, Terms, Formulas & Schemas
        {"2. Macros, Terms, Formulas & Schemas", "def_f", "def_f <nick> [\"<signature>\"] [<def>]",
         "Define a short or long Function Macro (with placeholders+def), Term (no placeholders+def), Function Schema (placeholders, no def), or Term Schema (neither).",
         "nick: unique nickname; \"signature\": optional multi-word syntax; def: optional term expression.",
         "Creates terminal tokens, U -> semiReduced rule (prompting priority on clash), stores AST/raw_macro_defs, long_names, and var_table.",
         "def_f empty \"∅\" ι x ∀ y ¬ ( y ∈ x )  |  def_f c_sch  |  def_f sum \"t1 + t2\""},
        {"2. Macros, Terms, Formulas & Schemas", "def_r", "def_r <nick> [\"<signature>\"] [<def>]",
         "Define a short or long Relation Macro, 1st-Order Formula, Relation Schema, or Formula Schema.",
         "nick: unique nickname; \"signature\": optional multi-word syntax; def: optional formula expression.",
         "Creates terminal tokens, F -> semiReduced rule (prompting priority on clash), stores AST/raw_macro_defs, long_names, and var_table.",
         "def_r sub \"t1 ⊆ t2\" ∀ px ( px ∈ t1 ⇒ px ∈ t2 )  |  def_r refl x = x  |  def_r Phi"},

        // 3. Axioms, Inference Rules & Descriptions
        {"3. Axioms, Inference Rules & Descriptions", "ua", "ua <f1> <axiom>",
         "Attempt to prove existing formula f1 using logical axiom E1, E2, E3, Q1, Q2 or ZFC axiom extension, regularity, specification, pairing, union, power, infinity, replacement, choice.",
         "f1: existing formula nickname; axiom: exact axiom name.",
         "If valid, inserts f1 into active env proven set and cascades any completed missions.",
         "ua refl E1  |  ua ext_thm extension"},
        {"3. Axioms, Inference Rules & Descriptions", "ir", "ir <g1> <rule> [p1 ... pn]",
         "Attempt to prove g1 from proven premises p1..pn using inference rule QR1 (Φ⇒Ψ(y) ⊢ Φ⇒∀x Ψ(x), y∈nv & y∉free(Φ),assumed), QR2 (Ψ(y)⇒Φ ⊢ ∃x Ψ(x)⇒Φ, y∈nv & y∉free(Φ),assumed), PC/PC1, or PC2.",
         "g1: goal formula; rule: QR1|QR2|PC|PC1|PC2; p1..pn: proven premise nicknames.",
         "If premises entail g1 under rule, marks g1 proven and cascades any completed missions.",
         "ir thm QR1 hyp_imp  |  ir conj PC2 f_a f_b"},
        {"3. Axioms, Inference Rules & Descriptions", "apply", "apply <axiom_or_rule|search> [args...]",
         "Lean-style command applying an axiom, inference rule, or bounded forward graph search directly to the active mission's target formula (disallowed in root env).",
         "axiom_or_rule: any ua axiom, QR1/QR2/PC/PC1/PC2 (with p1..pn), or search [time] [space].",
         "Proves active target on success, popping finished mission frame(s) and proving parent targets.",
         "apply E1  |  apply PC2 h_xy eq_xx e3_step  |  apply search 3.0 1500"},
        {"3. Axioms, Inference Rules & Descriptions", "apply2", "apply2 <QR1|QR2> <new_target> [fresh_var]",
         "Back-compute the premise required by QR1 (Φ⇒∀x Ψ(x) -> Φ⇒Ψ(v)) or QR2 ((∃x Ψ(x))⇒Φ -> Ψ(v)⇒Φ) for the active mission target (disallowed in root env).",
         "QR1|QR2: quantifier rule; new_target: new subgoal name; fresh_var: optional natural variable if bound x clashes/is assumed.",
         "Creates new_target formula (and fresh_var as NaturalVariable if new) and sets active mission target to new_target.",
         "apply2 QR1 step_f  |  apply2 QR2 ex_prem y"},
        {"3. Axioms, Inference Rules & Descriptions", "apply3", "apply3 <imp_thm> <new_target>",
         "Backward Modus Ponens: given proven implication Ψ ⇒ Φ matching active mission target Φ, changes target to premise Ψ (disallowed in root env).",
         "imp_thm: proven Ψ ⇒ Φ nickname; new_target: new subgoal formula name for Ψ.",
         "Creates new_target := Ψ and updates active mission target to new_target.",
         "apply3 imp_step subgoal_psi"},
        {"3. Axioms, Inference Rules & Descriptions", "epsilon", "epsilon <f1> <t1> <f2>",
         "Hilbert ε-operator introduction from a proven existential statement f1 := ∃x f(x).",
         "f1: proven ∃x f(x); t1: new term name; f2: new proven formula name.",
         "Creates term t1 := ε x f(x) and formula f2 := f(t1), marking f2 proven.",
         "epsilon ex_refl t_eps f_eps"},
        {"3. Axioms, Inference Rules & Descriptions", "iota", "iota <f1> <t1> <f2> <v1> <f3>",
         "Russell ι definite-description introduction from proven unique existence f1 := ∃x (f(x) ∧ ∀y (f(y) ⇒ x = y)).",
         "f1: proven unique-existence; t1: new term; f2: proven f(t1); v1: variable not free in f1; f3: proven ∀v1 (f(v1) ⇔ v1=t1).",
         "Creates t1, proven f2, proven f3 (and v1 as NaturalVariable if new).",
         "iota ex_uniq t_iota f_iota w f_equiv"},
        {"3. Axioms, Inference Rules & Descriptions", "auto", "auto <f1>",
         "Automated tactic: checks all axioms, safely strips Φ⇒∀x Ψ / ∃x Φ⇒Ψ (and CNF disjunction forms), and decomposes via PC2 clauses.",
         "f1: existing formula nickname.",
         "If all branches succeed, marks f1 proven in active env and cascades finished missions.",
         "auto taut_conj"},
        {"3. Axioms, Inference Rules & Descriptions", "search", "search <f1> [time_limit_sec] [space_limit]",
         "Dovetailing breadth-first forward graph search interleaving term/formula generation, unlocked axiom/tautology checks, MP/syllogism/Q1 closure, and QR1/QR2 rules within time/space budgets.",
         "f1: goal formula; time_limit_sec: max seconds (default 5.0); space_limit: max structures (default 2500).",
         "If f1 is derived within resource bounds (respecting level locks & assumed_vars), marks f1 proven and cascades finished missions.",
         "search goal  |  search syl 2.0 1500"},

        // 4. Expansion, Schemas, Substitution & Rewriting
        {"4. Expansion, Schemas, Substitution & Rewriting", "fold", "fold <macro> [n] <expr> <out>  OR  fold <macro> [n] [<new_target>]",
         "Expand n-th (or all if n omitted) occurrence of macro inside expr (-> out) or active mission target (in-place if new_target omitted).",
         "macro: tm/fm/fo/rm; n: 1-based index; expr/out: nicknames.",
         "Prompts for unbound placeholders/capture confirmation; creates out (or mutates target AST) preserving proven status if no capture.",
         "fold sub 1 claim claim_exp  |  fold sub 1"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "is", "is <src> [n] <schema> <concrete> <dst>",
         "Instantiate n-th (or all if n omitted) occurrence of schema with concrete object having a similar placeholder signature.",
         "src: term/formula; n: optional index; schema: ts/fs/fos/rs; concrete: compatible object; dst: new nickname.",
         "Creates dst; propagates proven flag if src was proven and no enclosing/internal variable capture occurred.",
         "is taut_sch P_sch refl taut_inst"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "st", "st <v1> <t1> [n] <src> <dst>",
         "Substitute n-th (or all if n omitted) explicit free occurrence of variable v1 with term t1 inside src.",
         "v1: variable; t1: replacement term; n: optional index; src: source; dst: new nickname.",
         "Fails if v1 is implicitly free; saves dst; propagates proven flag iff src proven and no capture.",
         "st x y 1 both_xx one_xy"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "cb", "cb <v1> <v2> [n] <src> <dst>",
         "Alpha-rename n-th (or all) explicit bound occurrence/binder of v1 to variable v2 inside src.",
         "v1: bound variable; v2: replacement variable; n: optional index; src: source; dst: new nickname.",
         "Fails if v1 is implicitly bound; saves dst; propagates proven flag iff no capture/shadowing.",
         "cb x z all_xx all_zz"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "ca", "ca <v1> <v2> [n] <src> <dst>",
         "Rename n-th (or all) explicit occurrences (both free and bound) of variable v1 to v2 inside src.",
         "v1, v2: variables; n: optional index; src: source; dst: new nickname.",
         "Fails if v1 appears implicitly; saves dst; propagates proven flag iff no capture.",
         "ca x z f1 f1_z"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "cnf", "cnf <f1> <f2>",
         "Convert formula f1 to equivalent prenex conjunctive normal form saved as f2.",
         "f1: source formula; f2: new formula nickname.",
         "Eliminates ⇒/⇔, pushes negations inward, pulls quantifiers, runs LK CNF on matrix; preserves proven.",
         "cnf f_imp f_cnf"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "dnf", "dnf <f1> <f2>",
         "Convert formula f1 to equivalent prenex disjunctive normal form saved as f2.",
         "f1: source formula; f2: new formula nickname.",
         "Computes prenex DNF via negated CNF matrix; preserves proven status of f1.",
         "dnf f_imp f_dnf"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "simp_l", "simp_l <eq_or_iff> [n] <src> <dst>",
         "Using proven f1 (t4 = t5 or f4 ⇔ f5), replace n-th (or all) occurrence of LHS with RHS in src.",
         "eq_or_iff: proven = or ⇔; n: optional index; src: source term/formula; dst: new nickname.",
         "Creates dst; propagates proven from src iff no binder capture occurs.",
         "simp_l h_eq goal_yx goal_yy"},
        {"4. Expansion, Schemas, Substitution & Rewriting", "simp_r", "simp_r <eq_or_iff> [n] <src> <dst>",
         "Using proven f1 (t4 = t5 or f4 ⇔ f5), replace n-th (or all) occurrence of RHS with LHS in src.",
         "eq_or_iff: proven = or ⇔; n: optional index; src: source term/formula; dst: new nickname.",
         "Creates dst; propagates proven from src iff no binder capture occurs.",
         "simp_r h_eq 1 goal_yy goal_xy"},

        // 5. Missions, Scopes & Proof Shortcuts
        {"5. Missions, Scopes & Proof Shortcuts", "mission", "mission <f1>",
         "Open a child proof environment targeting existing formula f1.",
         "f1: existing formula nickname.",
         "Pushes a new environment frame on env_stack with target=f1 and parent_prove=f1.",
         "mission sym"},
        {"5. Missions, Scopes & Proof Shortcuts", "contra", "contra <f1> <neg_f2> <bot_f3>",
         "Begin proof by contradiction for f1 inside a new child environment.",
         "f1: formula to prove; neg_f2: new assumed ¬f1 name; bot_f3: new ⊥ target name.",
         "Pushes child env with proven neg_f2 := ¬f1, free vars added to assumed_vars, target bot_f3 := ⊥, parent_prove=f1.",
         "contra russell not_rus bot_goal"},
        {"5. Missions, Scopes & Proof Shortcuts", "exit", "exit",
         "Exit active subproof mission without proving parent (or exit game level to level menu; exit creative root to quit).",
         "No arguments.",
         "In child mission: pops active env onto PermanentRecycleBin and rolls back local symbols/rules.",
         "exit"},
        {"5. Missions, Scopes & Proof Shortcuts", "intro", "intro <f1> <t1|v1> <f2>  OR  intro <v1|t1> <f2>",
         "Forward ∀/∃ elimination on f1 (t1 instantiates ∀; fresh v1 witnesses ∃ as AssumedVariable) OR backward target reduction on active mission (fresh v1 reduces ∀ as NaturalVariable; t1 witnesses ∃).",
         "f1: optional outer formula; t1/v1: term or new variable name; f2: mandatory resulting formula name.",
         "Creates f2 (and v1 for ∃-forward or ∀-backward); marks f2 proven in forward mode or updates active mission target in backward mode.",
         "intro u v_body  |  intro ex_f aw witness_f"},
        {"5. Missions, Scopes & Proof Shortcuts", "neg+", "neg+ <f1> <f2>  OR  neg+ <f1_or_f2>  OR  neg+",
         "Double negation introduction (Φ -> ¬¬Φ): 2 args create new f2; 1 arg modifies existing local f1 in-place OR transforms mission target into new f2; 0 args modifies mission target in-place.",
         "f1: source formula; f2: destination/target formula.",
         "Creates ¬¬ formula (preserving proven) or replaces local AST in-place pushing old AST to PermanentRecycleBin.",
         "neg+ p_a nn_pa  |  neg+ fresh_f  |  neg+"},
        {"5. Missions, Scopes & Proof Shortcuts", "neg-", "neg- <f1> <f2>  OR  neg- <f1_or_f2>  OR  neg-",
         "Double negation elimination (¬¬Φ -> Φ): 2 args create new f2; 1 arg unwraps existing local f1 in-place OR unwraps target to f2; 0 args modifies mission target in-place.",
         "f1: source ¬¬Φ; f2: destination/target formula.",
         "Creates stripped Φ (preserving proven) or replaces local AST in-place pushing old AST to PermanentRecycleBin.",
         "neg- nn_pa p_a  |  neg-"},
        {"5. Missions, Scopes & Proof Shortcuts", "and", "and <f1> <f2> <f3>",
         "Extract conjuncts f2 and f3 from conjunction f1 := f2 ∧ f3.",
         "f1: conjunction formula; f2, f3: new formula nicknames.",
         "Creates f2 and f3 in active env; if f1 was proven, marks both proven and cascades.",
         "and conj_ab left_a right_b"},
        {"5. Missions, Scopes & Proof Shortcuts", "or", "or <f1> <f2> <f3>",
         "Extract disjuncts f2 and f3 from disjunction f1 := f2 ∨ f3 as helper formulas.",
         "f1: disjunction formula; f2, f3: new formula nicknames.",
         "Creates unproven f2 and f3 in active env.",
         "or disj_ab opt_a opt_b"},
        {"5. Missions, Scopes & Proof Shortcuts", "split", "split <f1> <f2>",
         "When active mission target is f1 ∧ f2, sets active target to f1 and pushes child mission for f2 (disallowed in root).",
         "f1, f2: new nicknames for left and right conjunct subgoals.",
         "Creates f1, f2; sets current env target=f1; pushes child env targeting f2.",
         "split goal_left goal_right"},
        {"5. Missions, Scopes & Proof Shortcuts", "iff", "iff <f1> <f2>",
         "When active mission target is A ⇔ B, creates f1 := A ⇒ B and f2 := B ⇒ A, sets active target to f1, and pushes child mission targeting f2 (disallowed in root).",
         "f1, f2: new nicknames for forward (A ⇒ B) and backward (B ⇒ A) implication subgoals.",
         "Creates f1, f2; sets current env target=f1; pushes child env targeting f2.",
         "iff fwd_imp bwd_imp"},
        {"5. Missions, Scopes & Proof Shortcuts", "left", "left <f1>",
         "When active mission target is f1 ∨ f2, sets active mission target to left disjunct f1 (disallowed in root).",
         "f1: new nickname for left disjunct subgoal.",
         "Creates formula f1 and updates active env target to f1.",
         "left branch_a"},
        {"5. Missions, Scopes & Proof Shortcuts", "right", "right <f2>",
         "When active mission target is f1 ∨ f2, sets active mission target to right disjunct f2 (disallowed in root).",
         "f2: new nickname for right disjunct subgoal.",
         "Creates formula f2 and updates active env target to f2.",
         "right branch_b"},
        {"5. Missions, Scopes & Proof Shortcuts", "imply", "imply <f1> <f2>",
         "When active mission target is f1 ⇒ f2, assumes f1 locally and sets target to f2 (disallowed in root).",
         "f1: new assumed antecedent name; f2: new consequent target name.",
         "Creates f1 (marked proven locally) and f2, adds free vars of f1 to assumed_vars, sets active target=f2.",
         "imply h_eq goal_yx"},
        {"5. Missions, Scopes & Proof Shortcuts", "df", "df <f1>",
         "Unmark formula f1 as proven across all environments on the stack.",
         "f1: existing formula nickname.",
         "Erases f1 from env.proven across stack; saves ErasedProven record onto PermanentRecycleBin.",
         "df lemma_1"},

        // 6. Grammar Priority & Inspection
        {"6. Grammar Priority & Inspection", "priority", "priority <t1/f1> <float>",
         "Change parsing priority of macro/term/formula t1/f1's rule to <float> (higher breaks ambiguity later; default 0.0).",
         "t1/f1: object with rule; float: new priority value.",
         "Re-indexes rule_map/rule_table, recursively prompting on clashes; logs PriorityBatch to PermanentRecycleBin.",
         "priority norm 2.5"},
        {"6. Grammar Priority & Inspection", "occ", "occ <fold|is|st|cb|ca|simp_l|simp_r> ...",
         "Inspect and number all 1-based matching occurrences ([1], [2], ...) for a transformation/expansion command without mutating state.",
         "Subcommands: fold <macro> [src], is <src> <schema>, st|cb|ca <var> <src>, simp_l|simp_r <eq_iff> <src>.",
         "Highlights each match inline with its 1-based index n and prints a numbered breakdown.",
         "occ fold subset claim  |  occ st x both_xx  |  occ simp_l h_eq goal_yx"},
        {"6. Grammar Priority & Inspection", "print", "print <t1/f1>",
         "Print the 2D parse tree AST of object t1/f1 colored by height from leaf.",
         "t1/f1: constant, variable, term, formula, macro, or schema.",
         "Read-only terminal rendering (does not alter state, history, or recycle bins).",
         "print sub"},
        {"6. Grammar Priority & Inspection", "state", "state",
         "Display all environments bottom-to-top with red frame headers, orange category headings, black nicknames, and bracket-colored signatures/definitions.",
         "No arguments.",
         "Read-only inspection of stack, symbols, proven formulas, and assumed variables.",
         "state"},

        // 7. Persistence, History & Recycle Bins
        {"7. Persistence, History & Recycle Bins", "save", "save",
         "Save full session snapshot (globals, env stack, histories, recycle bins, swap link) to program_states/<name>.zfcstate + <name>.md.",
         "Interactive confirmation + unique filename (auto-calls show on collision). Disabled in Game Mode.",
         "Writes binary ZFC1 file and Markdown summary on disk; preserves undo/redo bins.",
         "save"},
        {"7. Persistence, History & Recycle Bins", "show", "show",
         "List all saved program state files in program_states/ with timestamps. Disabled in Game Mode.",
         "No arguments.",
         "Read-only directory listing.",
         "show"},
        {"7. Persistence, History & Recycle Bins", "load", "load",
         "List program_states/, prompt for filename and confirmation, and restore the complete saved session atomically. Disabled in Game Mode.",
         "Interactive filename + confirmation.",
         "Replaces live globals, env_stack, histories, and recycle bins with loaded snapshot.",
         "load"},
        {"7. Persistence, History & Recycle Bins", "save_h", "save_h",
         "Save entered non-meta commands since program start or last load_h to history_files/<name>.zfch. Disabled in Game Mode.",
         "Interactive confirmation + unique filename (auto-calls show_h on collision).",
         "Writes plain UTF-8 text script file to history_files/.",
         "save_h"},
        {"7. Persistence, History & Recycle Bins", "show_h", "show_h",
         "List all saved command history files in history_files/ with timestamps. Disabled in Game Mode.",
         "No arguments.",
         "Read-only directory listing.",
         "show_h"},
        {"7. Persistence, History & Recycle Bins", "load_h", "load_h",
         "List history_files/, prompt for filename and confirmation, reset save_h baseline, and replay commands sequentially. Disabled in Game Mode.",
         "Interactive filename + confirmation.",
         "Resets save_history checkpoint and executes each command line in order.",
         "load_h"},
        {"7. Persistence, History & Recycle Bins", "undo", "undo",
         "Reverse the last mutating command cleanly using PermanentRecycleBin (moving undone creations to TempRecycleBin).",
         "No arguments.",
         "Decrements history_cursor; restores popped envs/ASTs/priorities/proven flags or rolls back creations.",
         "undo"},
        {"7. Persistence, History & Recycle Bins", "redo", "redo",
         "Re-apply the last undone command cleanly using TempRecycleBin (moving re-destroyed items to PermanentRecycleBin).",
         "No arguments.",
         "Increments history_cursor and restores undone state transitions.",
         "redo"},
        {"7. Persistence, History & Recycle Bins", "swap", "swap <x>",
         "Move the bottom x oldest records from PermanentRecycleBin RAM deque onto secondary storage swap file. Disabled in Game Mode.",
         "x: positive integer <= PermanentRecycleBin RAM count.",
         "Appends canonical little-endian binary records to swap_file_path and updates swapped_out_count.",
         "swap 5"},
        {"7. Persistence, History & Recycle Bins", "restore", "restore <x>",
         "Restore the most recently swapped x records from disk back to the bottom of PermanentRecycleBin RAM deque. Disabled in Game Mode.",
         "x: positive integer <= swapped_out_count.",
         "Reads bottom records back into RAM deque in order and truncates swap_file_path.",
         "restore 5"},
        {"6. Environment & Introspection", "do", "do <x>",
         "Delete an unreferenced variable, macro, or placeholder object <x> along with its owned production rules (leaving tombstone slots). Rejects built-ins, assumed variables, mission targets/parents, and objects with non-zero dependency count.",
         "x: nickname of user-created symbol with total dependency count 0.",
         "Tombstones <x>, its owned rules, and any orphaned signature tokens; erases proven status; pushes DeletedObject record for undo/redo.",
         "do temp_f"},
        {"7. Persistence, History & Recycle Bins", "reorganise", "reorganise",
         "Compact all tombstone gaps in symbol_table and rule_table, rebuild all indices and AST IDs, and clear both recycle bins, swap files, and undo history (irreversible barrier).",
         "No arguments.",
         "Shifts active entries backward to remove tombstones, deletes swap file, empties recycle bins, and resets undo history.",
         "reorganise"},

        // 8. Game Mode & Documentation
        {"8. Game Mode & Documentation", "hint", "hint",
         "Reveal the next progressive hint for the active Game Mode level.",
         "No arguments (Game Mode only).",
         "Prints next hint string without modifying proof state, undo history, or recycle bins.",
         "hint"},
        {"8. Game Mode & Documentation", "help", "help [cmd]  (alias: guide [cmd])",
         "Display detailed color-formatted documentation for all commands (or a specific command <cmd>) with syntaxes, arguments, state changes, and examples.",
         "cmd: optional single command name to inspect.",
         "Read-only terminal reference printout.",
         "help  |  help fold  |  guide"},
    };

    string filter_cmd;
    if(!pc.args.empty()){
        filter_cmd = pc.args[0];
        if(filter_cmd == "guide") filter_cmd = "help";
    }

    auto col = [&](const string& code, const string& text){
        return ctx.use_color ? (code + text + "\033[0m") : text;
    };
    const string C_CAT = "\033[1;35m"; // bold magenta
    const string C_CMD = "\033[1;36m"; // bold cyan
    const string C_ARG = "\033[33m";   // yellow
    const string C_EFF = "\033[32m";   // green
    const string C_EX  = "\033[94m";   // bright blue
    const string C_DIM = "\033[90m";   // subtle label gray

    string last_cat;
    bool printed_any = false;
    for(const auto& e:entries){
        if(!filter_cmd.empty() && e.name != filter_cmd) continue;
        printed_any = true;
        if(e.cat != last_cat){
            *ctx.out << "\n" << col(C_CAT, "=== " + e.cat + " ===") << "\n";
            last_cat = e.cat;
        }
        *ctx.out << "  " << col(C_CMD, e.name) << "  " << col(C_ARG, e.syntax) << "\n";
        *ctx.out << "    " << e.desc << "\n";
        *ctx.out << "    " << col(C_DIM, "Args:   ") << col(C_ARG, e.args) << "\n";
        *ctx.out << "    " << col(C_DIM, "Effect: ") << col(C_EFF, e.effect) << "\n";
        *ctx.out << "    " << col(C_DIM, "Ex:     ") << col(C_EX, e.example) << "\n";
    }
    if(!printed_any){
        *ctx.out << "No help entry found for command '" << pc.args[0] << "'.\n";
    }
    return true;
}

// ======================= OCP Command Registry =======================

using cmd_fn = std::function<bool(command_context&, const parsed_command&)>;

static const unordered_map<string, cmd_fn>& get_registry(){
    static const unordered_map<string, cmd_fn> reg = {
        {"cv",   [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::nv, "V"); }},
        {"cpv",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::pv, "V"); }},
        {"cpt",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::pt, "T"); }},
        {"cpu",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::pu, "U"); }},
        {"cpf",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::pf, "F"); }},
        {"cdv",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::dv, ""); }},
        {"cdt",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::dt, ""); }},
        {"cdu",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::du, ""); }},
        {"cdf",  [](auto& c, const auto& p){ return cmd_create_simple_batch(c, p, stype::df, ""); }},
        {"cR",   cmd_cR},
        {"def_f",[](auto& c, const auto& p){ return cmd_def_macro(c, p, true); }},
        {"def_r",[](auto& c, const auto& p){ return cmd_def_macro(c, p, false); }},
        {"ua",   cmd_ua},
        {"ir",   cmd_ir},
        {"apply", cmd_apply},
        {"apply2", cmd_apply2},
        {"apply3", cmd_apply3},
        {"epsilon", cmd_epsilon},
        {"iota", cmd_iota},
        {"fold", cmd_fold},
        {"is",   cmd_is},
        {"st",   [](auto& c, const auto& p){ return cmd_st_cb_ca(c, p, 0); }},
        {"cb",   [](auto& c, const auto& p){ return cmd_st_cb_ca(c, p, 1); }},
        {"ca",   [](auto& c, const auto& p){ return cmd_st_cb_ca(c, p, 2); }},
        {"cnf",  [](auto& c, const auto& p){ return cmd_cnf_dnf(c, p, false); }},
        {"dnf",  [](auto& c, const auto& p){ return cmd_cnf_dnf(c, p, true); }},
        {"auto", cmd_auto},
        {"search", cmd_search},
        {"simp_l",[](auto& c, const auto& p){ return cmd_simp(c, p, true); }},
        {"simp_r",[](auto& c, const auto& p){ return cmd_simp(c, p, false); }},
        {"mission", cmd_mission},
        {"contra", cmd_contra},
        {"exit", cmd_exit},
        {"intro", cmd_intro},
        {"neg+", [](auto& c, const auto& p){ return cmd_neg(c, p, true); }},
        {"neg-", [](auto& c, const auto& p){ return cmd_neg(c, p, false); }},
        {"and",  [](auto& c, const auto& p){ return cmd_and_or(c, p, true); }},
        {"or",   [](auto& c, const auto& p){ return cmd_and_or(c, p, false); }},
        {"split", cmd_split},
        {"iff",   cmd_iff},
        {"left", [](auto& c, const auto& p){ return cmd_left_right(c, p, true); }},
        {"right",[](auto& c, const auto& p){ return cmd_left_right(c, p, false); }},
        {"imply", cmd_imply},
        {"df",   cmd_df},
        {"do",   cmd_do},
        {"reorganise", cmd_reorganise},
        {"priority", cmd_priority},
        {"occ",   cmd_occ},
        {"print", cmd_print},
        {"state", cmd_state},
        {"show", cmd_show},
        {"save", cmd_save},
        {"load", cmd_load},
        {"show_h", cmd_show_h},
        {"save_h", cmd_save_h},
        {"load_h", cmd_load_h},
        {"undo", cmd_undo},
        {"redo", cmd_redo},
        {"swap", cmd_swap},
        {"restore", cmd_restore},
        {"hint", cmd_hint},
        {"help", cmd_help},
        {"guide", cmd_help},
    };
    return reg;
}

static bool is_meta_command(const string& cmd){
    static const unordered_set<string> metas = {
        "undo", "redo", "save", "load", "show", "save_h", "load_h", "show_h",
        "swap", "restore", "reorganise", "occ", "print", "state", "hint", "help", "guide"
    };
    return metas.count(cmd) > 0;
}

static bool is_game_disabled_command(const string& cmd){
    static const unordered_set<string> disabled = {
        "save", "load", "save_h", "load_h", "show", "show_h", "swap", "restore"
    };
    return disabled.count(cmd) > 0;
}

bool execute_command(command_context& ctx, const string& line){
    parsed_command pc = parse_command_line(line);
    if(pc.cmd.empty()) return true;

    const auto& reg = get_registry();
    auto it = reg.find(pc.cmd);
    if(it == reg.end()) throw runtime_error("Unknown command: " + pc.cmd);

    if(ctx.game.active){
        if(is_game_disabled_command(pc.cmd))
            throw runtime_error("Command '" + pc.cmd + "' is disabled in game mode");
        if(ctx.game.locked_commands.count(pc.cmd))
            throw runtime_error("Command '" + pc.cmd + "' is locked in this level");
    }

    if(is_meta_command(pc.cmd)){
        bool keep_running = it->second(ctx, pc);
        ctx.command_history.push_back(line);
        return keep_running;
    }

    size_t pre_sym = symbol_table.size();
    size_t pre_rule = rule_table.size();
    vector<EnvMetaSnapshot> pre_stack = snapshot_stack_meta(ctx.env_stack);

    vector<RecycleRecord> destroyed_in_cmd;
    struct SinkReset{
        vector<RecycleRecord>*& slot;
        vector<RecycleRecord>* prev;
        ~SinkReset(){ slot = prev; }
    } sink_guard{ctx.active_destroyed_sink, ctx.active_destroyed_sink};
    ctx.active_destroyed_sink = &destroyed_in_cmd;

    bool keep_running = it->second(ctx, pc);
    ctx.command_history.push_back(line);
    if(!keep_running) return false;// root exit: terminate cleanly without recording history

    size_t post_sym = symbol_table.size();
    size_t post_rule = rule_table.size();
    bool mutated = !destroyed_in_cmd.empty() || post_sym != pre_sym || post_rule != pre_rule ||
                   env_stack_changed(pre_stack, ctx.env_stack);

    if(mutated){
        if(ctx.history_cursor < ctx.undo_history.size())
            ctx.undo_history.erase(ctx.undo_history.begin() + static_cast<std::ptrdiff_t>(ctx.history_cursor),
                                   ctx.undo_history.end());
        ctx.temp_bin.clear();
        for(auto& rec:destroyed_in_cmd) ctx.perm_bin.push_top(std::move(rec));

        HistoryRecord h;
        h.raw_cmd = line;
        h.pre_sym_sz = pre_sym;
        h.pre_rule_sz = pre_rule;
        h.post_sym_sz = post_sym;
        h.post_rule_sz = post_rule;
        h.pre_stack = std::move(pre_stack);
        h.post_stack = snapshot_stack_meta(ctx.env_stack);
        h.perm_pushed = destroyed_in_cmd.size();
        h.had_created_slice = (h.post_stack.size() > h.pre_stack.size()) ||
                              (h.post_stack.size() == h.pre_stack.size() &&
                               (post_sym > pre_sym || post_rule > pre_rule));

        ctx.undo_history.push_back(std::move(h));
        ctx.history_cursor = ctx.undo_history.size();
        ctx.save_history.push_back(line);
    }
    return keep_running;
}

void run_repl(command_context& ctx, std::istream& in){
    if(ctx.env_stack.empty()) init_root_env(ctx.env_stack);
    string line;
    while(true){
        *ctx.out << cmd_paint(ctx, "\033[1;33m", "[env:" + std::to_string(ctx.env_stack.size() - 1));
        if(ctx.env_stack.size() > 1 && ctx.env_stack.back().target != INVALID_SYM)
            *ctx.out << " " << cmd_paint(ctx, "\033[1;35m", "goal:" + symbol_table[ctx.env_stack.back().target].name);
        *ctx.out << cmd_paint(ctx, "\033[1;33m", "]") << cmd_paint(ctx, "\033[1;36m", "> ");
        ctx.out->flush();
        if(!std::getline(in, line)) break;
        try{
            if(!execute_command(ctx, line)) break;
        }catch(const std::exception& e){
            *ctx.out << cmd_paint(ctx, "\033[1;31m", string("Error: ") + e.what()) << "\n";
        }
    }
}
