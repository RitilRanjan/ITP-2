#pragma once

#include "itp_ast/types.hpp"
#include "itp_env/environment_stack.hpp"
#include <string>
#include <vector>

namespace itp::parser {

struct LexedDefResult {
    std::vector<ast::SymbolId> tokens;
    /// Positions in `tokens` where a RepetitionPlaceholder was stripped before Earley parsing.
    std::vector<std::pair<std::size_t, ast::SymbolId>> strippedRepetitions;
};

class Lexer final {
public:
    /// Lexes a Name argument: registers unknown words as Other terminals and maps placeholders to P/T/U/V/F/PF.
    static std::vector<ast::SymbolId> lexName(const std::vector<std::string>& words,
                                              env::EnvironmentStack& env);

    /// Lexes a Definition argument: throws "undefined primitive" if any word is unknown.
    static LexedDefResult lexDefinition(const std::vector<std::string>& words,
                                        const env::IEnvironmentReader& env);
};

} // namespace itp::parser
