#pragma once

#include "itp_env/grammar_table.hpp"
#include "itp_env/interfaces.hpp"
#include "itp_env/symbol_table.hpp"
#include <optional>
#include <unordered_set>
#include <vector>

namespace itp::env {

struct Environment {
    bool isRoot{false};
    std::optional<ast::SymbolId> targetFormulaId;
    std::optional<ast::SymbolId> parentFormulaId;
    std::size_t startSymbolIndex{0};
    std::size_t startRuleIndex{0};
    std::unordered_set<ast::SymbolId> provenFolFormulaIds;
    std::unordered_set<ast::SymbolId> assumedFreeVars;
};

/// Non-empty vector-backed stack of scoped proof environments.
class EnvironmentStack final : public IEnvironmentReader {
public:
    EnvironmentStack();

    GlobalSymbolTable& symbols() noexcept { return symbolTable_; }
    const GlobalSymbolTable& symbols() const noexcept { return symbolTable_; }

    GlobalGrammarTable& grammar() noexcept { return grammarTable_; }
    const GlobalGrammarTable& grammar() const noexcept { return grammarTable_; }
    const IGrammarReader& grammarReader() const noexcept { return grammarTable_; }

    Environment& activeFrame() noexcept { return frames_.back(); }
    const Environment& activeFrame() const noexcept { return frames_.back(); }
    std::size_t depth() const noexcept { return frames_.size(); }
    const std::vector<Environment>& frames() const noexcept { return frames_; }

    void pushSubEnvironment(ast::SymbolId targetFormulaId, ast::SymbolId parentFormulaId);
    /// Pops active frame (rolling back symbols & rules); throws if called on root.
    void popActive();

    /// Marks formulaId proven in active frame and cascade-pops any completed missions.
    /// Returns number of frames popped.
    std::size_t markProvenAndCascade(ast::SymbolId formulaId);

    // IEnvironmentReader
    std::optional<ast::SymbolId> lookupSymbol(const std::string& nickname) const override;
    const SymbolEntry& getSymbol(ast::SymbolId id) const override;
    std::size_t symbolCount() const noexcept override { return symbolTable_.size(); }
    const std::vector<std::string>* getLongName(ast::SymbolId id) const override;
    const ast::Node* getDefinition(ast::SymbolId id) const override;
    const VariableSummary* getVariableSummary(ast::SymbolId id) const override;
    bool isFormulaProven(ast::SymbolId id) const override;
    std::optional<ast::SymbolId> getTargetFormulaId() const override;
    bool isAssumedFreeVar(ast::SymbolId varId) const override;

private:
    void initRootEnvironment();

    std::vector<Environment> frames_;
    GlobalSymbolTable symbolTable_;
    GlobalGrammarTable grammarTable_;
};

} // namespace itp::env
