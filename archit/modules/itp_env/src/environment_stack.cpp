#include "itp_env/environment_stack.hpp"
#include <stdexcept>

namespace itp::env {

EnvironmentStack::EnvironmentStack() {
    initRootEnvironment();
}

void EnvironmentStack::initRootEnvironment() {
    Environment root;
    root.isRoot = true;
    root.startSymbolIndex = symbolTable_.size();
    root.startRuleIndex = grammarTable_.ruleCount();

    auto sym = [&](const std::string& tok) {
        return symbolTable_.insert(SymbolEntry{tok, ast::SymbolKind::Other, std::nullopt});
    };

    const auto lp = sym("(");
    const auto rp = sym(")");
    const auto eps = sym("ε");
    const auto iot = sym("ι");
    const auto neg = sym("¬");
    const auto lor = sym("∨");
    const auto land = sym("∧");
    const auto imp = sym("⇒");
    const auto iff = sym("⇔");
    const auto fa = sym("∀");
    const auto ex = sym("∃");
    const auto top = sym("⊤");
    const auto bot = sym("⊥");
    // Predefined ZFC predicates (=, ∈)
    sym("=");
    sym("∈");

    using namespace ast::predefined_nt;
    auto addRule = [&](ast::SymbolId lhs, std::vector<ast::SymbolId> rhs) {
        grammarTable_.insert(ProductionRule{lhs, std::move(rhs), 0.0f});
    };

    // 1. P -> T | F | PF
    addRule(P, {T});
    addRule(P, {F});
    addRule(P, {PF});

    // 2. T -> V | U | ( T ) | ε V F | ι V F
    addRule(T, {V});
    addRule(T, {U});
    addRule(T, {lp, T, rp});
    addRule(T, {eps, V, F});
    addRule(T, {iot, V, F});

    // 3. F -> ¬ F | F ∨ F | F ∧ F | F ⇒ F | F ⇔ F | ( F ) | ∀ V F | ∃ V F | ⊤ | ⊥
    addRule(F, {neg, F});
    addRule(F, {F, lor, F});
    addRule(F, {F, land, F});
    addRule(F, {F, imp, F});
    addRule(F, {F, iff, F});
    addRule(F, {lp, F, rp});
    addRule(F, {fa, V, F});
    addRule(F, {ex, V, F});
    addRule(F, {top});
    addRule(F, {bot});

    // 4. PF -> ( PF ) | PF ∧ PF | PF ∨ PF | PF ⇒ PF | PF ⇔ PF | ¬ PF | ⊤ | ⊥
    addRule(PF, {lp, PF, rp});
    addRule(PF, {PF, land, PF});
    addRule(PF, {PF, lor, PF});
    addRule(PF, {PF, imp, PF});
    addRule(PF, {PF, iff, PF});
    addRule(PF, {neg, PF});
    addRule(PF, {top});
    addRule(PF, {bot});

    frames_.push_back(std::move(root));
}

void EnvironmentStack::pushSubEnvironment(ast::SymbolId targetFormulaId, ast::SymbolId parentFormulaId) {
    Environment child;
    child.isRoot = false;
    child.targetFormulaId = targetFormulaId;
    child.parentFormulaId = parentFormulaId;
    child.startSymbolIndex = symbolTable_.size();
    child.startRuleIndex = grammarTable_.ruleCount();
    frames_.push_back(std::move(child));
}

void EnvironmentStack::popActive() {
    if (frames_.size() <= 1) {
        throw std::runtime_error("Cannot pop the root environment");
    }
    const Environment top = std::move(frames_.back());
    frames_.pop_back();
    symbolTable_.rollbackTo(top.startSymbolIndex);
    grammarTable_.rollbackTo(top.startRuleIndex);
}

std::size_t EnvironmentStack::markProvenAndCascade(ast::SymbolId formulaId) {
    frames_.back().provenFolFormulaIds.insert(formulaId);
    std::size_t popped = 0;
    while (!frames_.back().isRoot &&
           frames_.back().targetFormulaId.has_value() &&
           frames_.back().provenFolFormulaIds.count(*frames_.back().targetFormulaId) > 0) {
        const auto parentGoal = frames_.back().parentFormulaId;
        popActive();
        ++popped;
        if (parentGoal.has_value()) {
            frames_.back().provenFolFormulaIds.insert(*parentGoal);
        }
    }
    return popped;
}

std::optional<ast::SymbolId> EnvironmentStack::lookupSymbol(const std::string& nickname) const {
    return symbolTable_.lookup(nickname);
}

const SymbolEntry& EnvironmentStack::getSymbol(ast::SymbolId id) const {
    return symbolTable_.get(id);
}

const std::vector<std::string>* EnvironmentStack::getLongName(ast::SymbolId id) const {
    return symbolTable_.getLongName(id);
}

const ast::Node* EnvironmentStack::getDefinition(ast::SymbolId id) const {
    return symbolTable_.getDefinition(id);
}

const VariableSummary* EnvironmentStack::getVariableSummary(ast::SymbolId id) const {
    return symbolTable_.getVariableSummary(id);
}

bool EnvironmentStack::isFormulaProven(ast::SymbolId id) const {
    for (auto it = frames_.rbegin(); it != frames_.rend(); ++it) {
        if (it->provenFolFormulaIds.count(id) > 0) return true;
    }
    return false;
}

std::optional<ast::SymbolId> EnvironmentStack::getTargetFormulaId() const {
    return frames_.back().targetFormulaId;
}

bool EnvironmentStack::isAssumedFreeVar(ast::SymbolId varId) const {
    for (auto it = frames_.rbegin(); it != frames_.rend(); ++it) {
        if (it->assumedFreeVars.count(varId) > 0) return true;
    }
    return false;
}

} // namespace itp::env
