#include "AST.h"
#include <algorithm>
#include <cfloat>
#include <sstream>

unordered_map<size_t, u_pn> ast_table;
unordered_map<size_t, size_t> rule_to_symbol;
unordered_map<size_t, size_t> symbol_to_rule;
unordered_map<size_t, vector<pair<size_t, size_t>>> raw_macro_defs;
unordered_map<size_t, vs> long_names;
unordered_map<size_t, var_summary> var_table;

string format_lexed_tokens(const vector<pair<size_t, size_t>>& toks){
    string out;
    for(size_t i=0; i<toks.size(); ++i){
        size_t sp = toks[i].first;
        if(i > 0 && sp == 0) out += ' ';
        else if(i > 0) out.append(sp, ' ');
        size_t sid = toks[i].second;
        out += (sid < symbol_table.size()) ? symbol_table[sid].name : "?";
    }
    return out;
}

static const char* ANSI_PALETTE[] = {
    "\033[36m", "\033[33m", "\033[32m", "\033[35m", "\033[34m", "\033[91m"
};
static constexpr size_t PALETTE_SIZE = 6;

static inline bool is_var_kind(stype t){
    return t == stype::nv || t == stype::av;
}

static size_t lookup_symbol_or_invalid(const string& name){
    auto it = symbol_map.find(name);
    return it == symbol_map.end() ? static_cast<size_t>(-1) : it->second;
}

static bool is_binder_symbol(size_t sym_id){
    return sym_id == lookup_symbol_or_invalid("∀") || sym_id == lookup_symbol_or_invalid("∃") ||
           sym_id == lookup_symbol_or_invalid("ε") || sym_id == lookup_symbol_or_invalid("ι");
}

static size_t extract_single_leaf_id(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.size() != 1) return static_cast<size_t>(-1);
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    return lf ? lf->symbol_id : static_cast<size_t>(-1);
}

static bool is_binder_node(const Internal* in, size_t& bound_var_id){
    if(!in || in->children.size() != 3) return false;
    const auto* op = dynamic_cast<const leaf*>(in->children[0].get());
    if(!op || !is_binder_symbol(op->symbol_id)) return false;
    bound_var_id = extract_single_leaf_id(in->children[1].get());
    return bound_var_id != static_cast<size_t>(-1);
}

static const node* unwrap_p_wrapper(const node* n){
    auto pit = pre_defined_map.find("P");
    if(pit == pre_defined_map.end()) return n;
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(rule_table[in->rule_id]->first.LHS == pit->second && in->children.size() == 1)
            n = in->children[0].get();
        else break;
    }
    return n;
}

const node* unwrap_parens(const node* root){
    size_t lp = lookup_symbol_or_invalid("(");
    size_t rp = lookup_symbol_or_invalid(")");
    while(const auto* in = dynamic_cast<const Internal*>(root)){
        if(in->children.size() == 3){
            const auto* l0 = dynamic_cast<const leaf*>(in->children[0].get());
            const auto* l2 = dynamic_cast<const leaf*>(in->children[2].get());
            if(l0 && l2 && l0->symbol_id == lp && l2->symbol_id == rp){
                root = in->children[1].get();
                continue;
            }
        }
        break;
    }
    return root;
}

u_pn copy_ast(const node* root){
    if(!root) return nullptr;
    if(const auto* lf = dynamic_cast<const leaf*>(root)){
        auto res = std::make_unique<leaf>();
        res->origin_placeholder = lf->origin_placeholder;
        res->symbol_id = lf->symbol_id;
        res->space = lf->space;
        return res;
    }
    const auto* in = dynamic_cast<const Internal*>(root);
    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    res->children.reserve(in->children.size());
    for(const auto& ch:in->children) res->children.push_back(copy_ast(ch.get()));
    return res;
}

size_t subtree_size(const node* root){
    if(!root) return 0;
    if(dynamic_cast<const leaf*>(root)) return 1;
    const auto* in = dynamic_cast<const Internal*>(root);
    size_t ans = 1;
    for(const auto& ch:in->children) ans += subtree_size(ch.get());
    return ans;
}

size_t subtree_depth(const node* root){
    if(!root) return 0;
    if(dynamic_cast<const leaf*>(root)) return 0;
    const auto* in = dynamic_cast<const Internal*>(root);
    size_t best = 0;
    for(const auto& ch:in->children) best = std::max(best, subtree_depth(ch.get()) + 1);
    return best;
}

bool ast_equals(const node* a, const node* b, bool unwrap){
    if(unwrap){ a = unwrap_parens(a); b = unwrap_parens(b); }
    if(a == b) return true;
    if(!a || !b) return false;

    const auto* la = dynamic_cast<const leaf*>(a);
    const auto* lb = dynamic_cast<const leaf*>(b);
    if(la || lb) return la && lb && la->symbol_id == lb->symbol_id;

    const auto* ia = dynamic_cast<const Internal*>(a);
    const auto* ib = dynamic_cast<const Internal*>(b);
    if(ia->rule_id != ib->rule_id || ia->children.size() != ib->children.size()) return false;
    for(size_t i=0; i<ia->children.size(); ++i){
        if(!ast_equals(ia->children[i].get(), ib->children[i].get(), unwrap)) return false;
    }
    return true;
}

bool operator==(const node& a, const node& b){
    return ast_equals(&a, &b, true);
}

bool operator<(const node& a, const node& b){
    const auto* la = dynamic_cast<const leaf*>(&a);
    const auto* lb = dynamic_cast<const leaf*>(&b);
    if(la && lb) return la->symbol_id < lb->symbol_id;
    if(la != lb) return la != nullptr;

    const auto* ia = dynamic_cast<const Internal*>(&a);
    const auto* ib = dynamic_cast<const Internal*>(&b);
    if(ia->rule_id != ib->rule_id) return ia->rule_id < ib->rule_id;
    size_t m = std::min(ia->children.size(), ib->children.size());
    for(size_t i=0; i<m; ++i){
        if(*ia->children[i] < *ib->children[i]) return true;
        if(*ib->children[i] < *ia->children[i]) return false;
    }
    return ia->children.size() < ib->children.size();
}

static void pretty_print_rec(const node* n, string& out, size_t& depth, bool use_color, size_t lp, size_t rp){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        out.append(lf->space, ' ');
        if(lf->symbol_id == rp && depth > 0) --depth;
        if(use_color) out += ANSI_PALETTE[depth % PALETTE_SIZE];
        out += symbol_table[lf->symbol_id].name;
        if(lf->symbol_id == lp) ++depth;
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    for(const auto& ch:in->children) pretty_print_rec(ch.get(), out, depth, use_color, lp, rp);
}

string pretty_print_colored(const node* root, bool use_color){
    string out;
    size_t depth = 0;
    pretty_print_rec(root, out, depth, use_color, lookup_symbol_or_invalid("("), lookup_symbol_or_invalid(")"));
    if(use_color && !out.empty()) out += "\033[0m";
    return out;
}

static size_t utf8_display_width(const string& s){
    size_t w = 0;
    for(unsigned char c:s) if((c & 0xC0) != 0x80) ++w;
    return w;
}

struct TreeBox{
    string label;
    size_t height = 0;
    size_t width = 0;
    size_t label_w = 0;
    size_t center_x = 0;
    vector<TreeBox> children;
};

static TreeBox build_tree_box(const node* n){
    TreeBox box;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        box.label = symbol_table[lf->symbol_id].name;
        box.height = 0;
        box.label_w = std::max<size_t>(1, utf8_display_width(box.label));
        box.width = box.label_w;
        return box;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    box.label = symbol_table[rule_table[in->rule_id]->first.LHS].name;
    box.label_w = std::max<size_t>(1, utf8_display_width(box.label));
    if(in->children.empty()){
        box.height = 0;
        box.width = box.label_w;
        return box;
    }
    size_t children_w = 0, max_h = 0;
    for(size_t i=0; i<in->children.size(); ++i){
        TreeBox cb = build_tree_box(in->children[i].get());
        max_h = std::max(max_h, cb.height);
        children_w += cb.width + (i + 1 < in->children.size() ? 2 : 0);
        box.children.push_back(std::move(cb));
    }
    box.height = max_h + 1;
    box.width = std::max(box.label_w, children_w);
    return box;
}

static void assign_centers(TreeBox& box, size_t x_left){
    if(box.children.empty()){
        box.center_x = x_left + box.width / 2;
        return;
    }
    size_t cur = x_left;
    size_t total_cw = 0;
    for(size_t i=0; i<box.children.size(); ++i) total_cw += box.children[i].width + (i + 1 < box.children.size() ? 2 : 0);
    if(box.width > total_cw) cur += (box.width - total_cw) / 2;
    for(auto& ch:box.children){
        assign_centers(ch, cur);
        cur += ch.width + 2;
    }
    box.center_x = (box.children.front().center_x + box.children.back().center_x) / 2;
}

struct PlacedItem{ size_t x; string text; size_t height; bool colored; };

static void collect_tree_rows(const TreeBox& box, size_t level, vector<vector<PlacedItem>>& rows){
    if(rows.size() <= level * 2) rows.resize(level * 2 + 1);
    size_t start_x = box.center_x >= box.label_w / 2 ? box.center_x - box.label_w / 2 : 0;
    rows[level * 2].push_back(PlacedItem{start_x, box.label, box.height, true});
    if(box.children.empty()) return;

    if(rows.size() <= level * 2 + 1) rows.resize(level * 2 + 2);
    if(box.children.size() == 1){
        rows[level * 2 + 1].push_back(PlacedItem{box.center_x, "|", box.height, false});
    }else{
        size_t lx = box.children.front().center_x, rx = box.children.back().center_x;
        string bar;
        for(size_t x=lx; x<=rx; ++x){
            bool is_child = false;
            for(const auto& ch:box.children) if(ch.center_x == x){ is_child = true; break; }
            if(x == lx) bar += "+";
            else if(x == rx) bar += "+";
            else if(x == box.center_x || is_child) bar += "+";
            else bar += "-";
        }
        rows[level * 2 + 1].push_back(PlacedItem{lx, bar, box.height, false});
    }
    for(const auto& ch:box.children) collect_tree_rows(ch, level + 1, rows);
}

string format_tree(const node* root, bool use_color){
    if(!root) return "";
    TreeBox box = build_tree_box(root);
    assign_centers(box, 0);
    vector<vector<PlacedItem>> rows;
    collect_tree_rows(box, 0, rows);

    std::ostringstream out;
    for(auto& row:rows){
        std::sort(row.begin(), row.end(), [](const PlacedItem& a, const PlacedItem& b){ return a.x < b.x; });
        size_t col = 0;
        for(const auto& item:row){
            if(item.x > col){ out << string(item.x - col, ' '); col = item.x; }
            if(use_color && item.colored) out << ANSI_PALETTE[item.height % PALETTE_SIZE] << item.text << "\033[0m";
            else out << item.text;
            col += utf8_display_width(item.text);
        }
        out << "\n";
    }
    return out.str();
}

void print_tree(const node* root, bool use_color){
    std::cout << format_tree(root, use_color);
}

static void union_into(unordered_set<size_t>& dst, const unordered_set<size_t>& src){
    for(size_t id:src) dst.insert(id);
}

static void merge_macro_vars(size_t macro_id, size_t self_id, var_summary& out){
    if(macro_id == self_id) return;
    auto it = var_table.find(macro_id);
    if(it == var_table.end()) return;
    union_into(out.implicit_free, it->second.explicit_free);
    union_into(out.implicit_free, it->second.implicit_free);
    union_into(out.implicit_bound, it->second.explicit_bound);
    union_into(out.implicit_bound, it->second.implicit_bound);
}

static void analyze_rec(const node* n, unordered_map<size_t, size_t>& binders, size_t self_id, var_summary& out){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        size_t s = lf->symbol_id;
        if(is_var_kind(symbol_table[s].type)){
            if(binders.count(s)) out.explicit_bound.insert(s);
            else out.explicit_free.insert(s);
        }else merge_macro_vars(s, self_id, out);
        return;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    auto r_it = rule_to_symbol.find(in->rule_id);
    if(r_it != rule_to_symbol.end()) merge_macro_vars(r_it->second, self_id, out);

    size_t bound_v = 0;
    if(is_binder_node(in, bound_v)){
        if(is_var_kind(symbol_table[bound_v].type)) out.explicit_bound.insert(bound_v);
        ++binders[bound_v];
        analyze_rec(in->children[2].get(), binders, self_id, out);
        if(--binders[bound_v] == 0) binders.erase(bound_v);
        return;
    }
    for(const auto& ch:in->children) analyze_rec(ch.get(), binders, self_id, out);
}

var_summary analyze_variables(const node* root, size_t self_symbol_id){
    var_summary out;
    unordered_map<size_t, size_t> binders;
    analyze_rec(root, binders, self_symbol_id, out);
    return out;
}

void compute_var_summary(size_t symbol_id){
    auto it = ast_table.find(symbol_id);
    if(it != ast_table.end() && it->second) var_table[symbol_id] = analyze_variables(it->second.get(), symbol_id);
}

static unordered_set<size_t> collect_free_vars(const node* root){
    var_summary vs = analyze_variables(root);
    unordered_set<size_t> free = std::move(vs.explicit_free);
    union_into(free, vs.implicit_free);
    return free;
}

static void collect_macro_implicit_bound(size_t sym_id, unordered_set<size_t>& dst){
    auto it = var_table.find(sym_id);
    if(it == var_table.end()) return;
    union_into(dst, it->second.explicit_bound);
    union_into(dst, it->second.implicit_bound);
}

static bool is_single_var_term(const node* n, size_t target_var){
    const auto* in = dynamic_cast<const Internal*>(n);
    if(!in) return false;
    auto tit = pre_defined_map.find("T");
    if(tit == pre_defined_map.end() || rule_table[in->rule_id]->first.LHS != tit->second) return false;
    return extract_single_leaf_id(in) == target_var;
}

static size_t get_leading_space(const node* n){
    while(const auto* in = dynamic_cast<const Internal*>(n)){
        if(in->children.empty()) return 0;
        n = in->children[0].get();
    }
    const auto* lf = dynamic_cast<const leaf*>(n);
    return lf ? lf->space : 0;
}

static void set_leading_space(node* n, size_t sp){
    while(auto* in = dynamic_cast<Internal*>(n)){
        if(in->children.empty()) return;
        n = in->children[0].get();
    }
    if(auto* lf = dynamic_cast<leaf*>(n)) lf->space = sp;
}

static u_pn copy_with_space_from(const node* rep, const node* orig){
    u_pn out = copy_ast(rep);
    set_leading_space(out.get(), get_leading_space(orig));
    if(orig) out->origin_placeholder = orig->origin_placeholder;
    return out;
}

static u_pn subst_term_rec(const node* n, size_t target_var, const node* rep_unwrapped,
                           const unordered_set<size_t>& rep_free, size_t nth, size_t& count,
                           unordered_map<size_t, size_t>& binders, unordered_set<size_t>& macro_bound,
                           bool& changed){
    if(!n) return nullptr;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(lf->symbol_id == target_var && !binders.count(target_var)){
            ++count;
            if(nth == 0 || count == nth){
                for(size_t fv:rep_free) if(binders.count(fv) || macro_bound.count(fv)) changed = true;
                return copy_with_space_from(rep_unwrapped, lf);
            }
        }
        return copy_ast(lf);
    }

    const auto* in = dynamic_cast<const Internal*>(n);
    size_t bound_v = 0;
    if(is_binder_node(in, bound_v)){
        auto res = std::make_unique<Internal>();
        res->origin_placeholder = in->origin_placeholder;
        res->rule_id = in->rule_id;
        res->children.push_back(copy_ast(in->children[0].get()));
        res->children.push_back(copy_ast(in->children[1].get()));
        ++binders[bound_v];
        res->children.push_back(subst_term_rec(in->children[2].get(), target_var, rep_unwrapped, rep_free, nth, count, binders, macro_bound, changed));
        if(--binders[bound_v] == 0) binders.erase(bound_v);
        return res;
    }

    if(is_single_var_term(in, target_var) && !binders.count(target_var)){
        ++count;
        if(nth == 0 || count == nth){
            for(size_t fv:rep_free) if(binders.count(fv) || macro_bound.count(fv)) changed = true;
            return copy_with_space_from(rep_unwrapped, in);
        }
        return copy_ast(in);
    }

    unordered_set<size_t> added_mb;
    auto rit = rule_to_symbol.find(in->rule_id);
    if(rit != rule_to_symbol.end()){
        unordered_set<size_t> local_mb;
        collect_macro_implicit_bound(rit->second, local_mb);
        for(size_t v:local_mb) if(!macro_bound.count(v)){ macro_bound.insert(v); added_mb.insert(v); }
    }

    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    res->children.reserve(in->children.size());
    for(const auto& ch:in->children)
        res->children.push_back(subst_term_rec(ch.get(), target_var, rep_unwrapped, rep_free, nth, count, binders, macro_bound, changed));

    for(size_t v:added_mb) macro_bound.erase(v);
    return res;
}

bool has_term_capture(const node* root, size_t target_var, const node* replacement_term, size_t nth){
    return substitute_term_for_var(root, target_var, replacement_term, nth).satisfiability_changed;
}

subst_result substitute_term_for_var(const node* root, size_t target_var, const node* replacement_term, size_t nth){
    var_summary vs = analyze_variables(root);
    if(vs.implicit_free.count(target_var))
        throw runtime_error("Cannot substitute implicit free variable; expand definitions first");

    const node* rep_unwrapped = unwrap_p_wrapper(replacement_term);
    unordered_set<size_t> rep_free = collect_free_vars(rep_unwrapped);
    unordered_map<size_t, size_t> binders;
    unordered_set<size_t> macro_bound;
    size_t count = 0;
    bool changed = false;
    u_pn ast = subst_term_rec(root, target_var, rep_unwrapped, rep_free, nth, count, binders, macro_bound, changed);
    return subst_result{std::move(ast), changed};
}

enum class VarSubstMode{Free, Bound, All};

static bool contains_free_var(const node* n, size_t target_v, unordered_map<size_t, size_t>& binders){
    if(!n) return false;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(lf->symbol_id == target_v) return !binders.count(target_v);
        auto it = var_table.find(lf->symbol_id);
        return it != var_table.end() && (it->second.explicit_free.count(target_v) || it->second.implicit_free.count(target_v)) && !binders.count(target_v);
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    auto rit = rule_to_symbol.find(in->rule_id);
    if(rit != rule_to_symbol.end()){
        auto vit = var_table.find(rit->second);
        if(vit != var_table.end() && (vit->second.explicit_free.count(target_v) || vit->second.implicit_free.count(target_v)) && !binders.count(target_v))
            return true;
    }
    size_t bound_v = 0;
    if(is_binder_node(in, bound_v)){
        ++binders[bound_v];
        bool ans = contains_free_var(in->children[2].get(), target_v, binders);
        if(--binders[bound_v] == 0) binders.erase(bound_v);
        return ans;
    }
    for(const auto& ch:in->children) if(contains_free_var(ch.get(), target_v, binders)) return true;
    return false;
}

static size_t remap_var_rule_if_needed(size_t orig_rule_id, size_t old_v, size_t new_v, const node* orig_child, const node* new_child){
    if(old_v == new_v || orig_rule_id >= rule_table.size()) return orig_rule_id;
    const auto* lf_old = dynamic_cast<const leaf*>(orig_child);
    const auto* lf_new = dynamic_cast<const leaf*>(new_child);
    if(!lf_old || !lf_new || lf_old->symbol_id != old_v || lf_new->symbol_id != new_v) return orig_rule_id;
    auto vit = pre_defined_map.find("V");
    if(vit == pre_defined_map.end()) return orig_rule_id;
    const production_rule& pr = rule_table[orig_rule_id]->first;
    if(pr.LHS == vit->second && pr.RHS.size() == 1 && pr.RHS[0] == old_v){
        auto rit = rule_map.lower_bound(production_rule(vit->second, {new_v}, -FLT_MAX));
        if(rit != rule_map.end() && rit->first.LHS == vit->second && rit->first.RHS.size() == 1 && rit->first.RHS[0] == new_v)
            return rit->second;
    }
    return orig_rule_id;
}

static u_pn rename_binder_leaf(const node* n, size_t old_v, size_t new_v){
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        auto res = std::make_unique<leaf>();
        res->origin_placeholder = lf->origin_placeholder;
        res->symbol_id = (lf->symbol_id == old_v) ? new_v : lf->symbol_id;
        res->space = lf->space;
        return res;
    }
    const auto* in = dynamic_cast<const Internal*>(n);
    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    for(const auto& ch:in->children) res->children.push_back(rename_binder_leaf(ch.get(), old_v, new_v));
    if(res->children.size() == 1 && in->children.size() == 1)
        res->rule_id = remap_var_rule_if_needed(in->rule_id, old_v, new_v, in->children[0].get(), res->children[0].get());
    return res;
}

static u_pn change_var_rec(const node* n, size_t old_v, size_t new_v, VarSubstMode mode, size_t nth, size_t& count,
                          unordered_map<size_t, size_t>& active_rename_depth, unordered_map<size_t, size_t>& all_binders,
                          unordered_set<size_t>& macro_bound, bool new_exists_free, bool& changed){
    if(!n) return nullptr;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        if(active_rename_depth.count(old_v)){
            auto vit = var_table.find(lf->symbol_id);
            if(vit != var_table.end() && (vit->second.explicit_free.count(new_v) || vit->second.implicit_free.count(new_v)))
                changed = true;
        }
        if(lf->symbol_id == old_v && old_v != new_v){
            bool is_bound = all_binders.count(old_v) > 0;
            bool should_subst = false;
            if(mode == VarSubstMode::Bound) should_subst = active_rename_depth.count(old_v) > 0;
            else if(mode == VarSubstMode::Free){
                if(!is_bound){ ++count; should_subst = (nth == 0 || count == nth); }
            }else{
                if(is_bound) should_subst = active_rename_depth.count(old_v) > 0;
                else{ ++count; should_subst = (nth == 0 || count == nth); }
            }
            if(should_subst){
                if(all_binders.count(new_v) || macro_bound.count(new_v)) changed = true;
                if(!is_bound && new_exists_free) changed = true;
                auto res = std::make_unique<leaf>();
                res->origin_placeholder = lf->origin_placeholder;
                res->symbol_id = new_v;
                res->space = lf->space;
                return res;
            }
        }
        return copy_ast(lf);
    }

    const auto* in = dynamic_cast<const Internal*>(n);
    auto rit = rule_to_symbol.find(in->rule_id);
    unordered_set<size_t> added_mb;
    if(rit != rule_to_symbol.end()){
        auto vit = var_table.find(rit->second);
        if(vit != var_table.end()){
            if(active_rename_depth.count(old_v) && (vit->second.explicit_free.count(new_v) || vit->second.implicit_free.count(new_v)))
                changed = true;
            unordered_set<size_t> local_mb;
            collect_macro_implicit_bound(rit->second, local_mb);
            for(size_t v:local_mb) if(!macro_bound.count(v)){ macro_bound.insert(v); added_mb.insert(v); }
        }
    }

    size_t bound_v = 0;
    if(is_binder_node(in, bound_v)){
        bool rename_this_binder = false;
        if(bound_v == old_v && old_v != new_v && (mode == VarSubstMode::Bound || mode == VarSubstMode::All)){
            ++count;
            rename_this_binder = (nth == 0 || count == nth);
        }

        if(rename_this_binder){
            unordered_map<size_t, size_t> tmp_binders;
            if(contains_free_var(in->children[2].get(), new_v, tmp_binders)) changed = true;
            ++active_rename_depth[old_v];
        }
        ++all_binders[bound_v];

        auto res = std::make_unique<Internal>();
        res->origin_placeholder = in->origin_placeholder;
        res->rule_id = in->rule_id;
        res->children.push_back(copy_ast(in->children[0].get()));
        res->children.push_back(rename_this_binder ? rename_binder_leaf(in->children[1].get(), old_v, new_v) : copy_ast(in->children[1].get()));
        res->children.push_back(change_var_rec(in->children[2].get(), old_v, new_v, mode, nth, count, active_rename_depth, all_binders, macro_bound, new_exists_free, changed));

        if(--all_binders[bound_v] == 0) all_binders.erase(bound_v);
        if(rename_this_binder && --active_rename_depth[old_v] == 0) active_rename_depth.erase(old_v);
        for(size_t v:added_mb) macro_bound.erase(v);
        return res;
    }

    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    res->children.reserve(in->children.size());
    for(const auto& ch:in->children)
        res->children.push_back(change_var_rec(ch.get(), old_v, new_v, mode, nth, count, active_rename_depth, all_binders, macro_bound, new_exists_free, changed));
    if(res->children.size() == 1 && in->children.size() == 1)
        res->rule_id = remap_var_rule_if_needed(in->rule_id, old_v, new_v, in->children[0].get(), res->children[0].get());
    for(size_t v:added_mb) macro_bound.erase(v);
    return res;
}

static subst_result run_change_var(const node* root, size_t old_v, size_t new_v, VarSubstMode mode, size_t nth){
    var_summary vs = analyze_variables(root);
    if(mode == VarSubstMode::Free && vs.implicit_free.count(old_v))
        throw runtime_error("Cannot substitute implicit free variable; expand definitions first");
    if(mode == VarSubstMode::Bound && vs.implicit_bound.count(old_v))
        throw runtime_error("Cannot substitute implicit bound variable; expand definitions first");
    if(mode == VarSubstMode::All && (vs.implicit_free.count(old_v) || vs.implicit_bound.count(old_v)))
        throw runtime_error("Cannot substitute implicit variable; expand definitions first");

    bool new_exists_free = vs.explicit_free.count(new_v) || vs.implicit_free.count(new_v);
    unordered_map<size_t, size_t> active_rename, binders;
    unordered_set<size_t> macro_bound;
    size_t count = 0;
    bool changed = false;
    u_pn ast = change_var_rec(root, old_v, new_v, mode, nth, count, active_rename, binders, macro_bound, new_exists_free, changed);
    return subst_result{std::move(ast), changed};
}

subst_result change_free_var(const node* root, size_t old_var, size_t new_var, size_t nth){
    return run_change_var(root, old_var, new_var, VarSubstMode::Free, nth);
}

subst_result change_bound_var(const node* root, size_t old_var, size_t new_var, size_t nth){
    return run_change_var(root, old_var, new_var, VarSubstMode::Bound, nth);
}

subst_result change_all_var(const node* root, size_t old_var, size_t new_var, size_t nth){
    return run_change_var(root, old_var, new_var, VarSubstMode::All, nth);
}

static void find_occ_rec(const node* cur, const node* needle, bool unwrap, vs_t& path, vector<ast_occurrence>& out){
    if(!cur) return;
    bool is_paren_wrapper = unwrap && unwrap_parens(cur) != cur;
    if(!is_paren_wrapper && ast_equals(cur, needle, unwrap)) out.push_back(ast_occurrence{path, cur});
    if(const auto* in = dynamic_cast<const Internal*>(cur)){
        for(size_t i=0; i<in->children.size(); ++i){
            path.push_back(i);
            find_occ_rec(in->children[i].get(), needle, unwrap, path, out);
            path.pop_back();
        }
    }
}

vector<ast_occurrence> find_occurrences(const node* haystack, const node* needle, bool unwrap){
    vector<ast_occurrence> out;
    vs_t path;
    const node* norm_needle = unwrap_p_wrapper(needle);
    find_occ_rec(haystack, norm_needle, unwrap, path, out);
    return out;
}

const node* find_nth_occurrence(const node* haystack, const node* needle, size_t nth, bool unwrap){
    if(nth == 0) return nullptr;
    vector<ast_occurrence> matches = find_occurrences(haystack, needle, unwrap);
    return nth <= matches.size() ? matches[nth - 1].matched_node : nullptr;
}

static u_pn replace_occ_rec(const node* cur, const node* needle, const node* rep, bool unwrap, size_t nth, size_t& count){
    if(!cur) return nullptr;
    bool is_paren_wrapper = unwrap && unwrap_parens(cur) != cur;
    if(!is_paren_wrapper && ast_equals(cur, needle, unwrap)){
        ++count;
        if(nth == 0 || count == nth) return copy_with_space_from(rep, cur);
    }
    if(const auto* lf = dynamic_cast<const leaf*>(cur)) return copy_ast(lf);
    const auto* in = dynamic_cast<const Internal*>(cur);
    auto res = std::make_unique<Internal>();
    res->origin_placeholder = in->origin_placeholder;
    res->rule_id = in->rule_id;
    res->children.reserve(in->children.size());
    for(const auto& ch:in->children) res->children.push_back(replace_occ_rec(ch.get(), needle, rep, unwrap, nth, count));
    return res;
}

u_pn replace_nth_occurrence(const node* haystack, const node* needle, const node* replacement, size_t nth, bool unwrap){
    size_t count = 0;
    return replace_occ_rec(haystack, unwrap_p_wrapper(needle), unwrap_p_wrapper(replacement), unwrap, nth, count);
}
