#include "itp_parser/earley_parser.hpp"
#include "itp_parser/lexer.hpp"
#include "itp_parser/tokenizer.hpp"
#include <cassert>
#include <iostream>

using namespace itp::ast;
using namespace itp::env;
using namespace itp::parser;

static void testUtf8Tokenizer() {
    const auto toks = WordSplitter::split("∀x_1 (x_1∈α⇒⊥)");
    assert(toks.size() == 9);
    assert(toks[0] == "∀");
    assert(toks[1] == "x_1");
    assert(toks[2] == "(");
    assert(toks[3] == "x_1");
    assert(toks[4] == "∈");
    assert(toks[5] == "α");
    assert(toks[6] == "⇒");
    assert(toks[7] == "⊥");
    assert(toks[8] == ")");
}

static void testLexerAndEarley() {
    EnvironmentStack env;
    const auto xId = env.symbols().insert(SymbolEntry{"x", SymbolKind::NaturalVariable, std::nullopt});
    const auto yId = env.symbols().insert(SymbolEntry{"y", SymbolKind::NaturalVariable, std::nullopt});
    env.grammar().insert(ProductionRule{predefined_nt::V, {xId}, 0.0f});
    env.grammar().insert(ProductionRule{predefined_nt::V, {yId}, 0.0f});

    // Register infix relation x ∈ y
    env.symbols().insert(SymbolEntry{"t1", SymbolKind::TermPlaceholder, std::nullopt});
    env.symbols().insert(SymbolEntry{"t2", SymbolKind::TermPlaceholder, std::nullopt});
    const auto rhs = Lexer::lexName({"t1", "∈", "t2"}, env);
    env.grammar().insert(ProductionRule{predefined_nt::F, rhs, 0.0f});

    // Lex and parse ∀x (x ∈ y)
    const auto words = WordSplitter::split("∀x (x ∈ y)");
    const auto lexed = Lexer::lexDefinition(words, env);
    assert(lexed.strippedRepetitions.empty());

    const auto tree = AycockHorspoolEarleyParser::parse(lexed.tokens, env.grammarReader(), env);
    assert(tree != nullptr);
    const auto* root = dynamic_cast<const InternalNode*>(tree.get());
    assert(root != nullptr);
    assert(root->type() == InternalType::FirstOrderFormula);
    assert(root->children().size() == 3);

    // Unknown primitive in Definition mode must throw
    bool threw = false;
    try {
        Lexer::lexDefinition(WordSplitter::split("x ∈ unknown_var"), env);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
}

int main() {
    testUtf8Tokenizer();
    testLexerAndEarley();
    std::cout << "Phase 2 tests passed!\n";
    return 0;
}
