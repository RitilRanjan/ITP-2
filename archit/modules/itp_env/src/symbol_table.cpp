#include "itp_env/symbol_table.hpp"
#include <stdexcept>

namespace itp::env {

GlobalSymbolTable::GlobalSymbolTable() {
    // Reserve indices 0..5 for predefined CFG non-terminals (excluded from nicknameToId).
    const char* names[] = {"P", "T", "U", "V", "F", "PF"};
    for (const char* name : names) {
        entries_.push_back(SymbolEntry{name, ast::SymbolKind::PredefinedNonTerminal, std::nullopt});
    }
}

ast::SymbolId GlobalSymbolTable::insert(SymbolEntry entry) {
    if (entry.kind != ast::SymbolKind::PredefinedNonTerminal && !entry.nickname.empty()) {
        if (nicknameToId_.find(entry.nickname) != nicknameToId_.end()) {
            throw std::runtime_error("Duplicate nickname: " + entry.nickname);
        }
    }
    const auto id = static_cast<ast::SymbolId>(entries_.size());
    if (entry.kind != ast::SymbolKind::PredefinedNonTerminal && !entry.nickname.empty()) {
        nicknameToId_.emplace(entry.nickname, id);
    }
    entries_.push_back(std::move(entry));
    return id;
}

void GlobalSymbolTable::popLast() {
    if (entries_.size() <= ast::predefined_nt::COUNT) {
        throw std::runtime_error("Cannot pop predefined non-terminal symbols");
    }
    const auto id = static_cast<ast::SymbolId>(entries_.size() - 1);
    const auto& entry = entries_.back();
    if (!entry.nickname.empty()) {
        nicknameToId_.erase(entry.nickname);
    }
    longNames_.erase(id);
    macroDefinitions_.erase(id);
    precomputedVars_.erase(id);
    entries_.pop_back();
}

void GlobalSymbolTable::rollbackTo(std::size_t startSymbolIndex) {
    while (entries_.size() > startSymbolIndex) {
        popLast();
    }
}

std::optional<ast::SymbolId> GlobalSymbolTable::lookup(const std::string& nickname) const {
    const auto it = nicknameToId_.find(nickname);
    if (it == nicknameToId_.end()) return std::nullopt;
    return it->second;
}

const SymbolEntry& GlobalSymbolTable::get(ast::SymbolId id) const {
    if (id >= entries_.size()) {
        throw std::out_of_range("SymbolId out of range");
    }
    return entries_[id];
}

void GlobalSymbolTable::setDefiningRule(ast::SymbolId id, ast::RuleId ruleId) {
    if (id >= entries_.size()) throw std::out_of_range("SymbolId out of range");
    entries_[id].definingRuleId = ruleId;
}

void GlobalSymbolTable::setLongName(ast::SymbolId id, std::vector<std::string> words) {
    longNames_[id] = std::move(words);
}

void GlobalSymbolTable::setDefinition(ast::SymbolId id, std::unique_ptr<ast::Node> ast) {
    macroDefinitions_[id] = std::move(ast);
}

void GlobalSymbolTable::setVariableSummary(ast::SymbolId id, VariableSummary summary) {
    precomputedVars_[id] = std::move(summary);
}

const std::vector<std::string>* GlobalSymbolTable::getLongName(ast::SymbolId id) const {
    const auto it = longNames_.find(id);
    return it == longNames_.end() ? nullptr : &it->second;
}

const ast::Node* GlobalSymbolTable::getDefinition(ast::SymbolId id) const {
    const auto it = macroDefinitions_.find(id);
    return it == macroDefinitions_.end() ? nullptr : it->second.get();
}

const VariableSummary* GlobalSymbolTable::getVariableSummary(ast::SymbolId id) const {
    const auto it = precomputedVars_.find(id);
    return it == precomputedVars_.end() ? nullptr : &it->second;
}

} // namespace itp::env
