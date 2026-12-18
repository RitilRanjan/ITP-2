#pragma once

#include "itp_ast/node.hpp"
#include "itp_ast/types.hpp"
#include "itp_env/interfaces.hpp"
#include <memory>
#include <vector>

namespace itp::parser {

class AycockHorspoolEarleyParser final {
public:
    /// Parses `tokens` starting from `startSymbol` (default: predefined_nt::P).
    /// Throws std::runtime_error on syntax error.
    static std::unique_ptr<ast::Node> parse(const std::vector<ast::SymbolId>& tokens,
                                            const env::IGrammarReader& grammar,
                                            const env::IEnvironmentReader& env,
                                            ast::SymbolId startSymbol = ast::predefined_nt::P);
};

} // namespace itp::parser
