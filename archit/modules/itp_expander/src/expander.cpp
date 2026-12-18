#include "itp_expander/expander.hpp"
#include "itp_ast_ops/ast_ops.hpp"
#include <stdexcept>

namespace itp::expander {

namespace {

bool isSchemaKind(ast::SymbolKind k) noexcept {
    return k == ast::SymbolKind::FunctionSchema ||
           k == ast::SymbolKind::TermSchema ||
           k == ast::SymbolKind::RelationSchema ||
           k == ast::SymbolKind::FormulaSchema;
}

bool areCompatibleKinds(ast::SymbolKind schemaKind, ast::SymbolKind concreteKind) noexcept {
    switch (schemaKind) {
        case ast::SymbolKind::TermSchema:
            return concreteKind == ast::SymbolKind::Term;
        case ast::SymbolKind::FunctionSchema:
            return concreteKind == ast::SymbolKind::FunctionMacro;
        case ast::SymbolKind::FormulaSchema:
            return concreteKind == ast::SymbolKind::Formula;
        case ast::SymbolKind::RelationSchema:
            return concreteKind == ast::SymbolKind::RelationMacro;
        default:
            return false;
    }
}

void collectPlaceholders(const ast::Node& node,
                         const env::IEnvironmentReader& env,
                         std::vector<ast::SymbolId>& out) {
    if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
        const auto kind = env.getSymbol(lf->symbolId()).kind;
        if (ast::isPlaceholderKind(kind)) {
            out.push_back(lf->symbolId());
        }
        return;
    }
    if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
        for (const auto& ch : in->children()) {
            if (ch) collectPlaceholders(*ch, env, out);
        }
    }
}

} // namespace

std::vector<ExpansionMatch> DefinitionExpander::findOccurrences(
    const ast::Node& target,
    ast::SymbolId macroId,
    const env::IEnvironmentReader& env) const {
    const auto& macroEntry = env.getSymbol(macroId);
    if (!macroEntry.definingRuleId.has_value()) {
        return {};
    }
    const ast::RuleId targetRuleId = *macroEntry.definingRuleId;

    std::vector<ExpansionMatch> matches;
    std::vector<std::size_t> currentPath;

    auto walk = [&](auto& self, const ast::Node& node) -> void {
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            if (in->ruleId() == targetRuleId) {
                ExpansionMatch m;
                m.treePath = currentPath;
                matches.push_back(std::move(m));
            }
            for (std::size_t i = 0; i < in->children().size(); ++i) {
                if (in->children()[i]) {
                    currentPath.push_back(i);
                    self(self, *in->children()[i]);
                    currentPath.pop_back();
                }
            }
        }
    };

    walk(walk, target);
    return matches;
}

ExpandResult DefinitionExpander::expandNthFromLeft(
    const ast::Node& target,
    ast::SymbolId macroId,
    std::size_t oneBasedIndex,
    const env::IEnvironmentReader& env) const {
    const auto* defAst = env.getDefinition(macroId);
    if (!defAst) {
        throw std::runtime_error("Macro has no definition to expand");
    }
    const auto matches = findOccurrences(target, macroId, env);
    if (oneBasedIndex == 0 || oneBasedIndex > matches.size()) {
        throw std::out_of_range("Occurrence index out of range");
    }
    const auto& chosen = matches[oneBasedIndex - 1];

    auto expanded = defAst->copy();
    std::vector<ast::SymbolId> placeholders;
    collectPlaceholders(*expanded, env, placeholders);

    std::unordered_map<ast::SymbolId, const ast::Node*> bindings = chosen.standardBindings;
    std::vector<std::unique_ptr<ast::Node>> ownedPrompted;
    for (const auto phId : placeholders) {
        if (bindings.find(phId) == bindings.end()) {
            if (!promptProvider_) {
                throw std::runtime_error("Unbound placeholder in definition without prompt provider");
            }
            const auto kind = env.getSymbol(phId).kind;
            const auto chosenSym = promptProvider_->requestObjectNickname(phId, kind, env);
            ownedPrompted.push_back(std::make_unique<ast::LeafNode>(0, chosenSym));
            bindings[phId] = ownedPrompted.back().get();
        }
    }
    ast_ops::Substitutor::instantiatePlaceholders(expanded, bindings);

    auto resultAst = target.copy();
    if (chosen.treePath.empty()) {
        resultAst = std::move(expanded);
    } else {
        ast::Node* cur = resultAst.get();
        for (std::size_t i = 0; i + 1 < chosen.treePath.size(); ++i) {
            auto* in = dynamic_cast<ast::InternalNode*>(cur);
            cur = in->mutableChildren()[chosen.treePath[i]].get();
        }
        auto* parent = dynamic_cast<ast::InternalNode*>(cur);
        parent->mutableChildren()[chosen.treePath.back()] = std::move(expanded);
    }

    return ExpandResult{std::move(resultAst), false};
}

bool SchemaInstantiator::areNamesSimilar(ast::SymbolId schemaId,
                                         ast::SymbolId concreteId,
                                         const env::IEnvironmentReader& env,
                                         const env::IGrammarReader& grammar) {
    const auto& sEntry = env.getSymbol(schemaId);
    const auto& cEntry = env.getSymbol(concreteId);
    if (!isSchemaKind(sEntry.kind) || !areCompatibleKinds(sEntry.kind, cEntry.kind)) {
        return false;
    }
    if (!sEntry.definingRuleId.has_value() || !cEntry.definingRuleId.has_value()) {
        return false;
    }
    const auto& sRule = grammar.getRule(*sEntry.definingRuleId);
    const auto& cRule = grammar.getRule(*cEntry.definingRuleId);
    return sRule.lhs == cRule.lhs && sRule.rhs == cRule.rhs;
}

ExpandResult SchemaInstantiator::instantiateTheoremSchema(const ast::Node& provenSchemaFormula,
                                                          ast::SymbolId schemaId,
                                                          ast::SymbolId concreteId,
                                                          const env::IEnvironmentReader& env,
                                                          const env::IGrammarReader& grammar) {
    if (!areNamesSimilar(schemaId, concreteId, env, grammar)) {
        throw std::runtime_error("Concrete object does not have a similar name signature to schema");
    }
    const auto& sEntry = env.getSymbol(schemaId);
    const auto& cEntry = env.getSymbol(concreteId);
    const ast::RuleId oldRule = *sEntry.definingRuleId;
    const ast::RuleId newRule = *cEntry.definingRuleId;

    auto replaceWalk = [&](auto& self, const ast::Node& node) -> std::unique_ptr<ast::Node> {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            if (lf->symbolId() == schemaId) {
                return std::make_unique<ast::LeafNode>(newRule, concreteId);
            }
            return lf->copy();
        }
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            std::vector<std::unique_ptr<ast::Node>> ch;
            ch.reserve(in->children().size());
            for (const auto& c : in->children()) {
                ch.push_back(c ? self(self, *c) : nullptr);
            }
            const ast::RuleId rid = (in->ruleId() == oldRule) ? newRule : in->ruleId();
            return std::make_unique<ast::InternalNode>(rid, in->type(), std::move(ch));
        }
        return node.copy();
    };

    return ExpandResult{replaceWalk(replaceWalk, provenSchemaFormula), false};
}

} // namespace itp::expander
