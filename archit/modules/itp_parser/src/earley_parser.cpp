#include "itp_parser/earley_parser.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <unordered_set>

namespace itp::parser {

namespace {

struct EarleyItem {
    ast::RuleId ruleId;
    std::size_t dot;
    std::size_t start;

    bool operator==(const EarleyItem& o) const noexcept {
        return ruleId == o.ruleId && dot == o.dot && start == o.start;
    }
    bool operator<(const EarleyItem& o) const noexcept {
        return std::tie(ruleId, dot, start) < std::tie(o.ruleId, o.dot, o.start);
    }
};

struct DerivationChild {
    bool isTerminal{false};
    ast::SymbolId symbolId{0};
    std::size_t start{0};
    std::size_t end{0};
};

struct DerivationCandidate {
    ast::RuleId ruleId{0};
    float priority{0.0f};
    std::size_t firstChildEnd{0};
    std::vector<DerivationChild> children;
};

using SpanKey = std::tuple<ast::SymbolId, std::size_t, std::size_t>; // (lhs, start, end)

std::unordered_set<ast::SymbolId> computeNullable(const env::IGrammarReader& grammar) {
    std::unordered_set<ast::SymbolId> nullable;
    bool changed = true;
    while (changed) {
        changed = false;
        for (ast::RuleId id = 0; id < grammar.ruleCount(); ++id) {
            const auto& r = grammar.getRule(id);
            if (nullable.count(r.lhs) > 0) continue;
            bool allNull = true;
            for (const auto sym : r.rhs) {
                if (nullable.count(sym) == 0) {
                    allNull = false;
                    break;
                }
            }
            if (allNull) {
                nullable.insert(r.lhs);
                changed = true;
            }
        }
    }
    return nullable;
}

bool isBetterCandidate(const DerivationCandidate& cand, const DerivationCandidate& best) noexcept {
    // Higher priority = broken later (deeper in tree), so outer/root prefers LOWER priority.
    if (cand.priority != best.priority) {
        return cand.priority < best.priority;
    }
    // Tie-breaker: longest left operand.
    return cand.firstChildEnd > best.firstChildEnd;
}

ast::InternalType inferInternalType(ast::SymbolId lhs, const env::IEnvironmentReader& env) noexcept {
    using namespace ast::predefined_nt;
    if (lhs == T || lhs == U) return ast::InternalType::Term;
    if (lhs == F) return ast::InternalType::FirstOrderFormula;
    if (lhs == PF) return ast::InternalType::PropositionalFormula;
    if (lhs == P) return ast::InternalType::FirstOrderFormula;
    const auto& entry = env.getSymbol(lhs);
    if (entry.kind == ast::SymbolKind::RepetitionPlaceholder) {
        return ast::InternalType::RepetitionPlaceholder;
    }
    return ast::InternalType::Term;
}

std::unique_ptr<ast::Node> buildTree(const SpanKey& key,
                                     const std::map<SpanKey, DerivationCandidate>& bestDerivations,
                                     const env::IGrammarReader& grammar,
                                     const env::IEnvironmentReader& env) {
    const auto it = bestDerivations.find(key);
    if (it == bestDerivations.end()) {
        throw std::runtime_error("Internal Earley error: missing derivation");
    }
    const auto& cand = it->second;
    const auto& rule = grammar.getRule(cand.ruleId);

    // Unwrap start symbol P -> T | F | PF directly to its child.
    if (rule.lhs == ast::predefined_nt::P && cand.children.size() == 1 && !cand.children[0].isTerminal) {
        const auto& c = cand.children[0];
        return buildTree({c.symbolId, c.start, c.end}, bestDerivations, grammar, env);
    }

    std::vector<std::unique_ptr<ast::Node>> childNodes;
    childNodes.reserve(cand.children.size());
    for (const auto& c : cand.children) {
        if (c.isTerminal) {
            childNodes.push_back(std::make_unique<ast::LeafNode>(cand.ruleId, c.symbolId));
        } else {
            childNodes.push_back(buildTree({c.symbolId, c.start, c.end}, bestDerivations, grammar, env));
        }
    }
    return std::make_unique<ast::InternalNode>(cand.ruleId, inferInternalType(rule.lhs, env), std::move(childNodes));
}

} // namespace

std::unique_ptr<ast::Node> AycockHorspoolEarleyParser::parse(const std::vector<ast::SymbolId>& tokens,
                                                            const env::IGrammarReader& grammar,
                                                            const env::IEnvironmentReader& env,
                                                            ast::SymbolId startSymbol) {
    const std::size_t n = tokens.size();
    const auto nullable = computeNullable(grammar);

    std::vector<std::vector<EarleyItem>> chart(n + 1);
    std::vector<std::set<EarleyItem>> seen(n + 1);

    // Map each (item) -> best partial children list so far
    struct PartialKey {
        std::size_t col;
        EarleyItem item;
        bool operator<(const PartialKey& o) const noexcept {
            return std::tie(col, item) < std::tie(o.col, o.item);
        }
    };
    std::map<PartialKey, std::vector<DerivationChild>> partialChildren;
    std::map<SpanKey, DerivationCandidate> bestDerivations;

    auto addItem = [&](std::size_t col, const EarleyItem& item, std::vector<DerivationChild> children) {
        if (seen[col].insert(item).second) {
            chart[col].push_back(item);
            partialChildren[{col, item}] = std::move(children);
        }
    };

    for (const auto& [rid, rule] : grammar.findRulesByLhs(startSymbol)) {
        addItem(0, EarleyItem{rid, 0, 0}, {});
    }

    for (std::size_t col = 0; col <= n; ++col) {
        for (std::size_t idx = 0; idx < chart[col].size(); ++idx) {
            const EarleyItem item = chart[col][idx];
            const auto& rule = grammar.getRule(item.ruleId);
            const auto curChildren = partialChildren[{col, item}];

            if (item.dot < rule.rhs.size()) {
                const ast::SymbolId nextSym = rule.rhs[item.dot];
                const auto rulesForNext = grammar.findRulesByLhs(nextSym);
                if (!rulesForNext.empty()) {
                    // Predict
                    for (const auto& [rid, _] : rulesForNext) {
                        addItem(col, EarleyItem{rid, 0, col}, {});
                    }
                    // Aycock-Horspool nullable advancement
                    if (nullable.count(nextSym) > 0) {
                        auto nextCh = curChildren;
                        nextCh.push_back(DerivationChild{false, nextSym, col, col});
                        addItem(col, EarleyItem{item.ruleId, item.dot + 1, item.start}, std::move(nextCh));
                    }
                } else if (col < n && tokens[col] == nextSym) {
                    // Scan
                    auto nextCh = curChildren;
                    nextCh.push_back(DerivationChild{true, nextSym, col, col + 1});
                    addItem(col + 1, EarleyItem{item.ruleId, item.dot + 1, item.start}, std::move(nextCh));
                }
            } else {
                // Complete
                const SpanKey sk{rule.lhs, item.start, col};
                DerivationCandidate cand;
                cand.ruleId = item.ruleId;
                cand.priority = rule.priority;
                cand.children = curChildren;
                cand.firstChildEnd = curChildren.empty() ? col : curChildren.front().end;

                auto bestIt = bestDerivations.find(sk);
                if (bestIt == bestDerivations.end() || isBetterCandidate(cand, bestIt->second)) {
                    bestDerivations[sk] = std::move(cand);
                }

                // Advance waiting items in chart[item.start]
                const std::size_t parentCount = chart[item.start].size();
                for (std::size_t pIdx = 0; pIdx < parentCount; ++pIdx) {
                    const EarleyItem pItem = chart[item.start][pIdx];
                    const auto& pRule = grammar.getRule(pItem.ruleId);
                    if (pItem.dot < pRule.rhs.size() && pRule.rhs[pItem.dot] == rule.lhs) {
                        auto nextCh = partialChildren[{item.start, pItem}];
                        nextCh.push_back(DerivationChild{false, rule.lhs, item.start, col});
                        addItem(col, EarleyItem{pItem.ruleId, pItem.dot + 1, pItem.start}, std::move(nextCh));
                    }
                }
            }
        }
    }

    const SpanKey rootKey{startSymbol, 0, n};
    if (bestDerivations.find(rootKey) == bestDerivations.end()) {
        throw std::runtime_error("Syntax error: failed to parse expression");
    }
    return buildTree(rootKey, bestDerivations, grammar, env);
}

} // namespace itp::parser
