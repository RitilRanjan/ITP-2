#include "itp_ast_ops/ast_ops.hpp"
#include "itp_expander/expander.hpp"
#include "itp_parser/earley_parser.hpp"
#include "itp_parser/lexer.hpp"
#include "itp_parser/tokenizer.hpp"
#include <cassert>
#include <iostream>

using namespace itp::ast;
using namespace itp::env;
using namespace itp::parser;
using namespace itp::ast_ops;
using namespace itp::expander;

static void testVariableAnalysisAndSubstitution() {
    EnvironmentStack env;
    const auto xId = env.symbols().insert(SymbolEntry{"x", SymbolKind::NaturalVariable, std::nullopt});
    const auto yId = env.symbols().insert(SymbolEntry{"y", SymbolKind::NaturalVariable, std::nullopt});
    env.grammar().insert(ProductionRule{predefined_nt::V, {xId}, 0.0f});
    env.grammar().insert(ProductionRule{predefined_nt::V, {yId}, 0.0f});
    const auto eqRhs = Lexer::lexName({"t1", "=", "t2"}, env);
    // Register simple V = V rule for test
    env.grammar().insert(ProductionRule{predefined_nt::F, {predefined_nt::T, env.lookupSymbol("=").value(), predefined_nt::T}, 0.0f});
    (void)eqRhs;

    // ∀y (x = y)
    const auto lexed = Lexer::lexDefinition(WordSplitter::split("∀y (x = y)"), env);
    const auto ast = AycockHorspoolEarleyParser::parse(lexed.tokens, env.grammarReader(), env);

    const auto summary = VariableAnalyzer::analyze(*ast, env);
    assert(summary.explicitFree.count(xId) == 1);
    assert(summary.explicitBound.count(yId) == 1);

    // Substituting free x -> y must detect capture!
    const auto yTerm = std::make_unique<LeafNode>(0, yId);
    const auto res = Substitutor::substituteFreeVarWithTerm(*ast, xId, *yTerm, env);
    assert(res.satisfiabilityMayChange == true);

    // Pretty-printer & 2D tree visualizer
    PlainColorFormatter plain;
    TreePrinter printer(plain);
    const auto printed = printer.printPreorder(*ast, env);
    assert(!printed.empty());
    TreeVisualizer viz(plain);
    const auto treeStr = viz.renderTree2D(*ast, env);
    assert(!treeStr.empty());
}

static void testPropositionalTautology() {
    EnvironmentStack env;
    const auto p = env.symbols().insert(SymbolEntry{"p", SymbolKind::NaturalVariable, std::nullopt});
    const auto q = env.symbols().insert(SymbolEntry{"q", SymbolKind::NaturalVariable, std::nullopt});
    env.grammar().insert(ProductionRule{predefined_nt::V, {p}, 0.0f});
    env.grammar().insert(ProductionRule{predefined_nt::V, {q}, 0.0f});
    env.grammar().insert(ProductionRule{predefined_nt::F, {predefined_nt::T, env.lookupSymbol("=").value(), predefined_nt::T}, 0.0f});

    // (p = q) ⇒ (p = q)
    const auto lexed = Lexer::lexDefinition(WordSplitter::split("(p = q) ⇒ (p = q)"), env);
    const auto ast = AycockHorspoolEarleyParser::parse(lexed.tokens, env.grammarReader(), env);
    const auto prop = PropositionalAbstractor::toPropositionalForm(*ast, env);
    assert(TruthTableChecker::isTautology(*prop, env) == true);
}

int main() {
    testVariableAnalysisAndSubstitution();
    testPropositionalTautology();
    std::cout << "Phase 3 tests passed!\n";
    return 0;
}
