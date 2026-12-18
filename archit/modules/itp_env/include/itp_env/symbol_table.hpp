#pragma once

#include "itp_env/interfaces.hpp"
#include <memory>
#include <unordered_map>
#include <vector>

namespace itp::env {

/// Stack-indexed global symbol table with O(1) nickname lookup and O(1) LIFO rollback.
class GlobalSymbolTable final {
public:
    GlobalSymbolTable();

    ast::SymbolId insert(SymbolEntry entry);
    void popLast();
    void rollbackTo(std::size_t startSymbolIndex);

    std::optional<ast::SymbolId> lookup(const std::string& nickname) const;
    const SymbolEntry& get(ast::SymbolId id) const;
    std::size_t size() const noexcept { return entries_.size(); }

    void setDefiningRule(ast::SymbolId id, ast::RuleId ruleId);
    void setLongName(ast::SymbolId id, std::vector<std::string> words);
    void setDefinition(ast::SymbolId id, std::unique_ptr<ast::Node> ast);
    void setVariableSummary(ast::SymbolId id, VariableSummary summary);

    const std::vector<std::string>* getLongName(ast::SymbolId id) const;
    const ast::Node* getDefinition(ast::SymbolId id) const;
    const VariableSummary* getVariableSummary(ast::SymbolId id) const;

private:
    std::vector<SymbolEntry> entries_;
    std::unordered_map<std::string, ast::SymbolId> nicknameToId_;
    std::unordered_map<ast::SymbolId, std::vector<std::string>> longNames_;
    std::unordered_map<ast::SymbolId, std::unique_ptr<ast::Node>> macroDefinitions_;
    std::unordered_map<ast::SymbolId, VariableSummary> precomputedVars_;
};

} // namespace itp::env
