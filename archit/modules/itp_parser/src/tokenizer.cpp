#include "itp_parser/tokenizer.hpp"
#include <cctype>

namespace itp::parser {

namespace {
bool isIdentChar(unsigned char c) noexcept {
    return std::isalnum(c) != 0 || c == '_';
}

std::size_t utf8CharLen(unsigned char lead) noexcept {
    if ((lead & 0x80) == 0) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 1;
}
} // namespace

std::vector<std::string> WordSplitter::split(const std::string& line) {
    std::vector<std::string> tokens;
    const std::size_t n = line.size();
    std::size_t i = 0;
    while (i < n) {
        const auto c = static_cast<unsigned char>(line[i]);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            ++i;
            continue;
        }
        if (c < 0x80) {
            if (isIdentChar(c)) {
                const std::size_t start = i;
                while (i < n && static_cast<unsigned char>(line[i]) < 0x80 &&
                       isIdentChar(static_cast<unsigned char>(line[i]))) {
                    ++i;
                }
                tokens.emplace_back(line.substr(start, i - start));
            } else {
                tokens.emplace_back(1, line[i]);
                ++i;
            }
        } else {
            const std::size_t len = utf8CharLen(c);
            const std::size_t actual = (i + len <= n) ? len : (n - i);
            tokens.emplace_back(line.substr(i, actual));
            i += actual;
        }
    }
    return tokens;
}

} // namespace itp::parser
