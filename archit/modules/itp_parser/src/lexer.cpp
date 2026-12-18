#include "itp_parser/lexer.hpp"
#include <stdexcept>

namespace itp::parser {

namespace {
ast::SymbolId mapPlaceholderToNonTerminal(ast::SymbolKind kind, ast::SymbolId originalId) noexcept {
    using namespace ast::predefined_nt;
    switch (kind) {
        case ast::SymbolKind::TermPlaceholder:
        case ast::SymbolKind::DistinctTermPlaceholder:
            return T;
        case ast::SymbolKind::VariablePlaceholder:
        case ast::SymbolKind::DistinctVariablePlaceholder:
            return V;
        case ast::SymbolKind::FormulaPlaceholder:
        case ast::SymbolKind::DistinctFormulaPlaceholder:
            return F;
        case ast::SymbolKind::NonVarTermPlaceholder:
        case ast::SymbolKind::DistinctNonVarTermPlaceholder:
            return U;
        default:
            return originalId;
    }
}
} // namespace

std::vector<ast::SymbolId> Lexer::lexName(const std::vector<std::string>& words,
                                          env::EnvironmentStack& env) {
    std::vector<ast::SymbolId> rhs;
    rhs.reserve(words.size());
    for (const auto& w : words) {
        auto idOpt = env.lookupSymbol(w);
        if (!idOpt.has_value()) {
            const auto newId = env.symbols().insert(
                env::SymbolEntry{w, ast::SymbolKind::Other, std::nullopt});
            rhs.push_back(newId);
        } else {
            const auto& entry = env.getSymbol(*idOpt);
            rhs.push_back(mapPlaceholderToNonTerminal(entry.kind, *idOpt));
        }
    }
    return rhs;
}

LexedDefResult Lexer::lexDefinition(const std::vector<std::string>& words,
                                    const env::IEnvironmentReader& env) {
    LexedDefResult res;
    res.tokens.reserve(words.size());
    for (std::size_t i = 0; i < words.size(); ++i) {
        const auto idOpt = env.lookupSymbol(words[i]);
        if (!idOpt.has_value()) {
            throw std::runtime_error("undefined primitive: " + words[i]);
        }
        const auto& entry = env.getSymbol(*idOpt);
        if (entry.kind == ast::SymbolKind::RepetitionPlaceholder) {
            res.strippedRepetitions.emplace_back(i, *idOpt);
        } else {
            res.tokens.push_back(*idOpt);
        }
    }
    return res;
}

} // namespace itp::parser
