#pragma once

#include "itp_ast/node.hpp"
#include "itp_ast/types.hpp"
#include "itp_ast_ops/color_formatter.hpp"
#include "itp_env/interfaces.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace itp::ast_ops {

struct SubstResult {
    std::unique_ptr<ast::Node> newAst;
    bool satisfiabilityMayChange{false};
};

class TreeMetrics final {
public:
    static std::size_t subtreeSize(const ast::Node& root);
    static std::size_t depth(const ast::Node& root);
};

class AstComparator final {
public:
    /// Unwraps redundant ( T ), ( F ), ( PF ) as a read-only view when unwrapParens is true.
    static bool equals(const ast::Node& a, const ast::Node& b,
                       const env::IEnvironmentReader& env, bool unwrapParens = true);
    static const ast::Node* unwrapParensView(const ast::Node* node,
                                             const env::IEnvironmentReader& env);
};

class TreePrinter final {
public:
    explicit TreePrinter(const IColorFormatter& formatter) : formatter_(formatter) {}
    std::string printPreorder(const ast::Node& root, const env::IEnvironmentReader& env) const;

private:
    const IColorFormatter& formatter_;
};

class TreeVisualizer final {
public:
    explicit TreeVisualizer(const IColorFormatter& formatter) : formatter_(formatter) {}
    std::string renderTree2D(const ast::Node& root, const env::IEnvironmentReader& env) const;

private:
    const IColorFormatter& formatter_;
};

class VariableAnalyzer final {
public:
    /// Computes explicitFree, explicitBound, implicitFree, implicitBound in one preorder pass.
    static env::VariableSummary analyze(const ast::Node& root,
                                        const env::IEnvironmentReader& env,
                                        ast::SymbolId selfMacroId = ast::INVALID_SYMBOL_ID);
};

class Substitutor final {
public:
    /// Substitutes free occurrences of targetVar with replacementTerm.
    /// Throws if targetVar is implicitly free in root.
    static SubstResult substituteFreeVarWithTerm(const ast::Node& root,
                                                 ast::SymbolId targetVar,
                                                 const ast::Node& replacementTerm,
                                                 const env::IEnvironmentReader& env);

    static SubstResult substituteVarAll(const ast::Node& root, ast::SymbolId oldVar,
                                        ast::SymbolId newVar, const env::IEnvironmentReader& env);
    static SubstResult substituteVarFree(const ast::Node& root, ast::SymbolId oldVar,
                                         ast::SymbolId newVar, const env::IEnvironmentReader& env);
    static SubstResult substituteVarBound(const ast::Node& root, ast::SymbolId oldVar,
                                          ast::SymbolId newVar, const env::IEnvironmentReader& env);

    /// Replaces placeholder LeafNodes in macroAst in-place with low-level Nodes.
    static void instantiatePlaceholders(
        std::unique_ptr<ast::Node>& macroAst,
        const std::unordered_map<ast::SymbolId, const ast::Node*>& bindings);
};

class PropositionalAbstractor final {
public:
    /// Replaces distinct atomic relations and quantified formulas with distinct PropVars.
    static std::unique_ptr<ast::Node> toPropositionalForm(const ast::Node& folFormula,
                                                          const env::IEnvironmentReader& env);
};

class TruthTableChecker final {
public:
    static bool isTautology(const ast::Node& propFormula, const env::IEnvironmentReader& env);
};

} // namespace itp::ast_ops
