#pragma once

#include "itp_env/interfaces.hpp"
#include <map>
#include <vector>

namespace itp::env {

/// Ordered CFG store with O(log n) LHS range queries and O(1) iterator-anchored priority updates.
class GlobalGrammarTable final : public IGrammarReader {
public:
    using RuleMap = std::map<ProductionRule, ast::RuleId>;

    ast::RuleId insert(ProductionRule rule);
    bool exists(ast::SymbolId lhs, const std::vector<ast::SymbolId>& rhs, float priority) const;
    std::vector<float> getPrioritiesFor(ast::SymbolId lhs, const std::vector<ast::SymbolId>& rhs) const;

    /// Erases old map entry via ruleById[id], re-inserts with newPriority, and updates ruleById[id].
    void updatePriority(ast::RuleId id, float newPriority);

    void popLast();
    void rollbackTo(std::size_t startRuleIndex);

    const ProductionRule& getRule(ast::RuleId id) const override;
    std::size_t ruleCount() const noexcept override { return ruleById_.size(); }
    std::vector<std::pair<ast::RuleId, const ProductionRule*>> findRulesByLhs(ast::SymbolId lhs) const override;

private:
    RuleMap ruleToId_;
    std::vector<RuleMap::iterator> ruleById_;
};

} // namespace itp::env
