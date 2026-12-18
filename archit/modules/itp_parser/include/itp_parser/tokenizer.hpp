#pragma once

#include <string>
#include <vector>

namespace itp::parser {

/// Splits REPL input into tokens:
/// - [a-zA-Z0-9_]+ kept as single token
/// - whitespace/tabs discarded
/// - every other ASCII char and every multi-byte UTF-8 codepoint emitted as its own token
class WordSplitter final {
public:
    static std::vector<std::string> split(const std::string& line);
};

} // namespace itp::parser
