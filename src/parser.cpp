#include "parser.h"
#include <cfloat>
#include <tuple>

struct EarleyState{
    size_t rule_id, dot, start;
    bool operator==(const EarleyState& other) const = default;
};

struct EarleyStateHash{
    size_t operator()(const EarleyState& s) const noexcept{
        size_t h1 = std::hash<size_t>{}(s.rule_id);
        size_t h2 = std::hash<size_t>{}(s.dot);
        size_t h3 = std::hash<size_t>{}(s.start);
        h1 ^= h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2);
        h1 ^= h3 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2);
        return h1;
    }
};

struct PairHash{
    size_t operator()(const pair<size_t, size_t>& p) const noexcept{
        size_t h1 = std::hash<size_t>{}(p.first);
        size_t h2 = std::hash<size_t>{}(p.second);
        return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }
};

using SpanKey = std::tuple<size_t, size_t, size_t>;// (LHS, start, end)

struct SpanKeyHash{
    size_t operator()(const SpanKey& k) const noexcept{
        size_t h1 = std::hash<size_t>{}(std::get<0>(k));
        size_t h2 = std::hash<size_t>{}(std::get<1>(k));
        size_t h3 = std::hash<size_t>{}(std::get<2>(k));
        h1 ^= h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2);
        h1 ^= h3 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2);
        return h1;
    }
};

enum class EdgeKind{Scan, NullJump, Complete};

struct BackEdge{
    EdgeKind kind;
    size_t prev_k, prev_idx, extra;// Scan: token_pos; NullJump: null_rule_id; Complete: child_idx in col k
};

static inline bool is_non_terminal(size_t sym_id){
    return symbol_table[sym_id].type == stype::on || symbol_table[sym_id].type == stype::R;
}

static inline bool is_nullable(size_t sym_id){
    return symbol_table[sym_id].type == stype::R;
}

static size_t find_null_rule_id(size_t lhs_sym){
    production_rule probe(lhs_sym, {}, -FLT_MAX);
    auto it = rule_map.lower_bound(probe);
    if(it != rule_map.end() && it->first.LHS == lhs_sym && it->first.RHS.empty()) return it->second;
    throw runtime_error("Nullable repetition symbol missing epsilon rule: " + symbol_table[lhs_sym].name);
}

static u_pn clone_ast(const node* n){
    return copy_ast(n);
}

static inline bool is_regular_placeholder(size_t sym_id){
    if(sym_id == static_cast<size_t>(-1)) return false;
    stype t = symbol_table[sym_id].type;
    return t == stype::pv || t == stype::pu || t == stype::pt || t == stype::pf;
}

static inline bool is_distinct_placeholder(size_t sym_id){
    if(sym_id == static_cast<size_t>(-1)) return false;
    stype t = symbol_table[sym_id].type;
    return t == stype::dv || t == stype::du || t == stype::dt || t == stype::df;
}

static bool rule_needs_ph_check(size_t rule_id){
    auto it = rule_slot_placeholders.find(rule_id);
    if(it == rule_slot_placeholders.end()) return false;
    unordered_set<size_t> seen;
    for(size_t ph:it->second){
        if(ph == static_cast<size_t>(-1)) continue;
        if(symbol_table[ph].type == stype::R) return true;
        if((is_regular_placeholder(ph) || is_distinct_placeholder(ph)) && !seen.insert(ph).second) return true;
    }
    return false;
}

static bool collect_regular_bindings_in_rep(const node* rep_node, size_t r_lhs,
                                            unordered_map<size_t, const node*>& bound){
    const auto* in = dynamic_cast<const Internal*>(rep_node);
    if(!in || rule_table[in->rule_id]->first.LHS != r_lhs) return true;
    for(const auto& ch:in->children){
        size_t ph = ch->origin_placeholder;
        if(ph == static_cast<size_t>(-1)) continue;
        if(symbol_table[ph].type == stype::R){
            if(!collect_regular_bindings_in_rep(ch.get(), ph, bound)) return false;
        }else if(is_regular_placeholder(ph)){
            auto [it, inserted] = bound.emplace(ph, ch.get());
            if(!inserted && !ast_equals(it->second, ch.get(), false)) return false;
        }
    }
    return true;
}

static bool verify_children_placeholders(size_t rule_id, const vu_pn& children){
    auto it = rule_slot_placeholders.find(rule_id);
    if(it == rule_slot_placeholders.end() || it->second.size() != children.size()) return true;
    unordered_map<size_t, const node*> bound;
    unordered_map<size_t, const node*> local_distinct;
    for(size_t i=0; i<children.size(); ++i){
        size_t ph = it->second[i];
        if(ph == static_cast<size_t>(-1)) continue;
        if(symbol_table[ph].type == stype::R){
            if(!collect_regular_bindings_in_rep(children[i].get(), ph, bound)) return false;
        }else if(is_regular_placeholder(ph)){
            auto [bit, inserted] = bound.emplace(ph, children[i].get());
            if(!inserted && !ast_equals(bit->second, children[i].get(), false)) return false;
        }else if(is_distinct_placeholder(ph)){
            auto [dit, inserted] = local_distinct.emplace(ph, children[i].get());
            if(!inserted && !ast_equals(dit->second, children[i].get(), false)) return false;
        }
    }
    return true;
}

struct EarleyParserContext{
    const vs_t& tokens;
    const vs_t& spaces;
    size_t n;

    vector<vector<EarleyState>> chart;
    vector<unordered_map<EarleyState, size_t, EarleyStateHash>> state_index;
    vector<unordered_map<size_t, vector<size_t>>> waiters;
    vector<vector<vector<BackEdge>>> edges;
    vector<unordered_map<pair<size_t, size_t>, vector<size_t>, PairHash>> completed;
    unordered_map<SpanKey, u_pn, SpanKeyHash> memo;
    set<SpanKey> active_spans;

    EarleyParserContext(const vs_t& toks, const vs_t& sp)
        : tokens(toks), spaces(sp), n(toks.size()), chart(n + 1), state_index(n + 1),
          waiters(n + 1), edges(n + 1), completed(n + 1){}

    size_t add_state(size_t k, size_t rule_id, size_t dot, size_t start){
        EarleyState st{rule_id, dot, start};
        auto [it, inserted] = state_index[k].emplace(st, chart[k].size());
        if(!inserted) return it->second;

        size_t idx = chart[k].size();
        chart[k].push_back(st);
        edges[k].emplace_back();
        const auto& rhs = rule_table[rule_id]->first.RHS;
        if(dot < rhs.size() && is_non_terminal(rhs[dot])) waiters[k][rhs[dot]].push_back(idx);
        return idx;
    }

    void predict_for(size_t sym, size_t k){
        auto v_it = pre_defined_map.find("V");
        if(v_it != pre_defined_map.end() && sym == v_it->second){
            if(k < n){
                production_rule probe(sym, {tokens[k]}, -FLT_MAX);
                for(auto it = rule_map.lower_bound(probe);
                    it != rule_map.end() && it->first.LHS == sym &&
                    !it->first.RHS.empty() && it->first.RHS[0] == tokens[k];
                    ++it) add_state(k, it->second, 0, k);
            }
            return;
        }
        production_rule probe(sym, {}, -FLT_MAX);
        for(auto it = rule_map.lower_bound(probe); it != rule_map.end() && it->first.LHS == sym; ++it)
            add_state(k, it->second, 0, k);
    }

    void run_earley(size_t start_symbol){
        predict_for(start_symbol, 0);
        for(size_t k=0; k<=n; ++k){
            for(size_t idx=0; idx<chart[k].size(); ++idx){
                const EarleyState st = chart[k][idx];
                const production_rule& rule = rule_table[st.rule_id]->first;
                if(st.dot == rule.RHS.size()){
                    completed[k][{rule.LHS, st.start}].push_back(idx);
                    if(is_nullable(rule.LHS) && st.start == k) continue;
                    auto wit = waiters[st.start].find(rule.LHS);
                    if(wit == waiters[st.start].end()) continue;
                    for(size_t w_idx:wit->second){
                        const EarleyState w = chart[st.start][w_idx];
                        size_t new_idx = add_state(k, w.rule_id, w.dot + 1, w.start);
                        edges[k][new_idx].push_back(BackEdge{EdgeKind::Complete, st.start, w_idx, idx});
                    }
                }else{
                    size_t sym = rule.RHS[st.dot];
                    if(is_non_terminal(sym)){
                        predict_for(sym, k);
                        if(is_nullable(sym)){
                            size_t new_idx = add_state(k, st.rule_id, st.dot + 1, st.start);
                            edges[k][new_idx].push_back(BackEdge{EdgeKind::NullJump, k, idx, find_null_rule_id(sym)});
                        }
                    }else if(k < n && tokens[k] == sym){
                        size_t new_idx = add_state(k + 1, st.rule_id, st.dot + 1, st.start);
                        edges[k + 1][new_idx].push_back(BackEdge{EdgeKind::Scan, k, idx, k});
                    }
                }
            }
        }
    }

    struct ChosenPath{
        bool valid = false;
        vs_t split_ends;
        vector<BackEdge> step_edges;
    };

    ChosenPath find_best_path(size_t k, size_t idx, unordered_map<pair<size_t, size_t>, ChosenPath, PairHash>& path_memo){
        auto mit = path_memo.find({k, idx});
        if(mit != path_memo.end()) return mit->second;

        const EarleyState& st = chart[k][idx];
        if(st.dot == 0) return path_memo[{k, idx}] = ChosenPath{true, {}, {}};

        ChosenPath best;
        for(const BackEdge& e:edges[k][idx]){
            if(e.kind == EdgeKind::Complete){
                const production_rule& child_rule = rule_table[chart[k][e.extra].rule_id]->first;
                SpanKey child_key{child_rule.LHS, e.prev_k, k};
                if(active_spans.count(child_key)) continue;
                if(!extract_best_span(child_rule.LHS, e.prev_k, k)) continue;
            }
            ChosenPath prefix = find_best_path(e.prev_k, e.prev_idx, path_memo);
            if(!prefix.valid) continue;

            prefix.split_ends.push_back(k);
            prefix.step_edges.push_back(e);
            if(!best.valid || prefix.split_ends > best.split_ends) best = std::move(prefix);
        }
        return path_memo[{k, idx}] = std::move(best);
    }

    vu_pn build_children(const vector<BackEdge>& step_edges, const vs_t& split_ends){
        vu_pn children;
        children.reserve(step_edges.size());
        for(size_t i=0; i<step_edges.size(); ++i){
            const BackEdge& e = step_edges[i];
            size_t child_end = split_ends[i];
            if(e.kind == EdgeKind::Scan){
                auto lf = std::make_unique<leaf>();
                lf->symbol_id = tokens[e.extra];
                lf->space = spaces[e.extra];
                children.push_back(std::move(lf));
            }else if(e.kind == EdgeKind::NullJump){
                auto null_node = std::make_unique<Internal>();
                null_node->rule_id = e.extra;
                children.push_back(std::move(null_node));
            }else{
                const production_rule& child_rule = rule_table[chart[child_end][e.extra].rule_id]->first;
                u_pn child_ast = extract_best_span(child_rule.LHS, e.prev_k, child_end);
                if(!child_ast) throw runtime_error("Internal error extracting child AST span");
                children.push_back(std::move(child_ast));
            }
        }
        return children;
    }

    struct ConsistentCandidate{
        ChosenPath path;
        vu_pn children;
    };

    void find_best_consistent_rec(size_t k, size_t idx, size_t rule_id,
                                  vector<BackEdge>& rev_edges, vs_t& rev_ends,
                                  ConsistentCandidate& best){
        const EarleyState& st = chart[k][idx];
        if(st.dot == 0){
            vs_t ends(rev_ends.rbegin(), rev_ends.rend());
            if(best.path.valid && ends <= best.path.split_ends) return;
            vector<BackEdge> step_edges(rev_edges.rbegin(), rev_edges.rend());
            vu_pn children = build_children(step_edges, ends);
            if(!verify_children_placeholders(rule_id, children)) return;
            best.path = ChosenPath{true, std::move(ends), std::move(step_edges)};
            best.children = std::move(children);
            return;
        }

        for(const BackEdge& e:edges[k][idx]){
            if(e.kind == EdgeKind::Complete){
                const production_rule& child_rule = rule_table[chart[k][e.extra].rule_id]->first;
                SpanKey child_key{child_rule.LHS, e.prev_k, k};
                if(active_spans.count(child_key)) continue;
                if(!extract_best_span(child_rule.LHS, e.prev_k, k)) continue;
            }
            rev_ends.push_back(k);
            rev_edges.push_back(e);
            find_best_consistent_rec(e.prev_k, e.prev_idx, rule_id, rev_edges, rev_ends, best);
            rev_edges.pop_back();
            rev_ends.pop_back();
        }
    }

    u_pn extract_best_span(size_t lhs, size_t start, size_t end){
        SpanKey key{lhs, start, end};
        auto mit = memo.find(key);
        if(mit != memo.end()) return clone_ast(mit->second.get());
        if(active_spans.count(key)) return nullptr;

        auto cit = completed[end].find({lhs, start});
        if(cit == completed[end].end() || cit->second.empty()) return nullptr;

        active_spans.insert(key);
        bool found = false;
        float best_priority = 0.0f;
        size_t best_rule_id = 0;
        ChosenPath best_path;
        vu_pn best_children;

        for(size_t c_idx:cit->second){
            size_t r_id = chart[end][c_idx].rule_id;
            float prio = rule_table[r_id]->first.priority;
            if(found && prio > best_priority) continue;

            if(rule_needs_ph_check(r_id)){
                vector<BackEdge> rev_edges;
                vs_t rev_ends;
                ConsistentCandidate cand;
                find_best_consistent_rec(end, c_idx, r_id, rev_edges, rev_ends, cand);
                if(!cand.path.valid) continue;
                if(!found || prio < best_priority ||
                   (prio == best_priority && cand.path.split_ends > best_path.split_ends)){
                    found = true;
                    best_priority = prio;
                    best_rule_id = r_id;
                    best_path = std::move(cand.path);
                    best_children = std::move(cand.children);
                }
            }else{
                unordered_map<pair<size_t, size_t>, ChosenPath, PairHash> path_memo;
                ChosenPath path = find_best_path(end, c_idx, path_memo);
                if(!path.valid) continue;

                if(!found || prio < best_priority || (prio == best_priority && path.split_ends > best_path.split_ends)){
                    found = true;
                    best_priority = prio;
                    best_rule_id = r_id;
                    best_path = std::move(path);
                    best_children.clear();
                }
            }
        }
        active_spans.erase(key);
        if(!found) return nullptr;

        auto root = std::make_unique<Internal>();
        root->rule_id = best_rule_id;
        root->children = !best_children.empty() ? std::move(best_children) : build_children(best_path.step_edges, best_path.split_ends);

        auto sit = rule_slot_placeholders.find(best_rule_id);
        if(sit != rule_slot_placeholders.end() && sit->second.size() == root->children.size()){
            for(size_t i=0; i<root->children.size(); ++i) root->children[i]->origin_placeholder = sit->second[i];
        }

        memo[key] = clone_ast(root.get());
        return root;
    }
};

static void ast_to_string_rec(const node* n, string& out){
    if(!n) return;
    if(const auto* lf = dynamic_cast<const leaf*>(n)){
        out.append(lf->space, ' ');
        out += symbol_table[lf->symbol_id].name;
        return;
    }
    if(const auto* in = dynamic_cast<const Internal*>(n))
        for(const auto& ch:in->children) ast_to_string_rec(ch.get(), out);
}

u_pn parse_tokens(const vs_t& tokens, const vs_t& spaces, size_t start_symbol_id){
    if(tokens.size() != spaces.size()) throw runtime_error("Token and space sequence sizes do not match");
    if(tokens.empty() && !is_nullable(start_symbol_id)) throw runtime_error("Failed to parse empty input");

    EarleyParserContext ctx(tokens, spaces);
    ctx.run_earley(start_symbol_id);
    u_pn result = ctx.extract_best_span(start_symbol_id, 0, tokens.size());
    if(!result) throw runtime_error("Failed to parse token sequence from start symbol " + symbol_table[start_symbol_id].name);
    return result;
}

u_pn parse_definition(const string& input, size_t start_symbol_id){
    auto [spaces, tokens] = lexer(input, symbol_table, false);
    return parse_tokens(tokens, spaces, start_symbol_id);
}

string ast_to_string(const node* root){
    string out;
    ast_to_string_rec(root, out);
    return out;
}
