#pragma once

#include "itp_ast/node.hpp"
#include "itp_ast/types.hpp"
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

namespace itp::env {

/// Precomputed variable sets (stored as SymbolIds) for a term, formula, or macro.
struct VariableSummary {
    std::unordered_set<ast::SymbolId> explicitFree;
    std::unordered_set<ast::SymbolId> explicitBound;
    std::unordered_set<ast::SymbolId> implicitFree;
    std::unordered_set<ast::SymbolId> implicitBound;
};

struct SymbolEntry {
    std::string nickname;
    ast::SymbolKind kind;
    std::optional<ast::RuleId> definingRuleId;
};

struct ProductionRule {
    ast::SymbolId lhs;
    std::vector<ast::SymbolId> rhs;
    float priority{0.0f};

    bool operator<(const ProductionRule& other) const noexcept {
        if (lhs != other.lhs) return lhs < other.lhs;
        if (rhs != other.rhs) return rhs < other.rhs;
        return priority < other.priority;
    }
};

/// Read-only view of the environment stack for AST ops, prover, and expander (ISP + DIP).
class IEnvironmentReader {
public:
    virtual ~IEnvironmentReader() = default;

    virtual std::optional<ast::SymbolId> lookupSymbol(const std::string& nickname) const = 0;
    virtual const SymbolEntry& getSymbol(ast::SymbolId id) const = 0;
    virtual std::size_t symbolCount() const noexcept = 0;

    virtual const std::vector<std::string>* getLongName(ast::SymbolId id) const = 0;
    virtual const ast::Node* getDefinition(ast::SymbolId id) const = 0;
    virtual const VariableSummary* getVariableSummary(ast::SymbolId id) const = 0;

    virtual bool isFormulaProven(ast::SymbolId id) const = 0;
    virtual std::optional<ast::SymbolId> getTargetFormulaId() const = 0;
    virtual bool isAssumedFreeVar(ast::SymbolId varId) const = 0;
};

/// Read-only view of the CFG for the Earley parser (ISP + DIP).
class IGrammarReader {
public:
    virtual ~IGrammarReader() = default;

    virtual const ProductionRule& getRule(ast::RuleId id) const = 0;
    virtual std::size_t ruleCount() const noexcept = 0;
    virtual std::vector<std::pair<ast::RuleId, const ProductionRule*>> findRulesByLhs(ast::SymbolId lhs) const = 0;
};

} // namespace itp::env
