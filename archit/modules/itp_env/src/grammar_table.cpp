#include "itp_env/grammar_table.hpp"
#include <limits>
#include <stdexcept>

namespace itp::env {

ast::RuleId GlobalGrammarTable::insert(ProductionRule rule) {
    if (ruleToId_.find(rule) != ruleToId_.end()) {
        throw std::runtime_error("Duplicate production rule with identical LHS, RHS, and priority");
    }
    const auto id = static_cast<ast::RuleId>(ruleById_.size());
    auto [it, inserted] = ruleToId_.emplace(std::move(rule), id);
    ruleById_.push_back(it);
    return id;
}

bool GlobalGrammarTable::exists(ast::SymbolId lhs, const std::vector<ast::SymbolId>& rhs, float priority) const {
    return ruleToId_.find(ProductionRule{lhs, rhs, priority}) != ruleToId_.end();
}

std::vector<float> GlobalGrammarTable::getPrioritiesFor(ast::SymbolId lhs, const std::vector<ast::SymbolId>& rhs) const {
    std::vector<float> result;
    const ProductionRule low{lhs, rhs, -std::numeric_limits<float>::infinity()};
    for (auto it = ruleToId_.lower_bound(low); it != ruleToId_.end(); ++it) {
        if (it->first.lhs != lhs || it->first.rhs != rhs) break;
        result.push_back(it->first.priority);
    }
    return result;
}

void GlobalGrammarTable::updatePriority(ast::RuleId id, float newPriority) {
    if (id >= ruleById_.size()) {
        throw std::out_of_range("RuleId out of range");
    }
    auto oldIt = ruleById_[id];
    ProductionRule updated = oldIt->first;
    updated.priority = newPriority;
    if (ruleToId_.find(updated) != ruleToId_.end()) {
        throw std::runtime_error("Priority clash: rule with same LHS, RHS, and priority already exists");
    }
    ruleToId_.erase(oldIt);
    auto [newIt, inserted] = ruleToId_.emplace(std::move(updated), id);
    ruleById_[id] = newIt;
}

void GlobalGrammarTable::popLast() {
    if (ruleById_.empty()) {
        throw std::runtime_error("Cannot pop from empty grammar table");
    }
    ruleToId_.erase(ruleById_.back());
    ruleById_.pop_back();
}

void GlobalGrammarTable::rollbackTo(std::size_t startRuleIndex) {
    while (ruleById_.size() > startRuleIndex) {
        popLast();
    }
}

const ProductionRule& GlobalGrammarTable::getRule(ast::RuleId id) const {
    if (id >= ruleById_.size()) {
        throw std::out_of_range("RuleId out of range");
    }
    return ruleById_[id]->first;
}

std::vector<std::pair<ast::RuleId, const ProductionRule*>> GlobalGrammarTable::findRulesByLhs(ast::SymbolId lhs) const {
    std::vector<std::pair<ast::RuleId, const ProductionRule*>> result;
    const ProductionRule low{lhs, {}, -std::numeric_limits<float>::infinity()};
    for (auto it = ruleToId_.lower_bound(low); it != ruleToId_.end(); ++it) {
        if (it->first.lhs != lhs) break;
        result.emplace_back(it->second, &it->first);
    }
    return result;
}

} // namespace itp::env
