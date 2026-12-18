#include "itp_ast_ops/color_formatter.hpp"
#include <array>

namespace itp::ast_ops {

std::string AnsiColorFormatter::formatToken(const std::string& token, int depthOrHeight) const {
    static constexpr std::array<const char*, 6> kPalette = {
        "\033[36m", // cyan
        "\033[32m", // green
        "\033[33m", // yellow
        "\033[35m", // magenta
        "\033[34m", // blue
        "\033[91m"  // bright red
    };
    const int idx = (depthOrHeight % static_cast<int>(kPalette.size()) + static_cast<int>(kPalette.size())) %
                    static_cast<int>(kPalette.size());
    return std::string(kPalette[static_cast<std::size_t>(idx)]) + token + "\033[0m";
}

std::string AnsiColorFormatter::formatSemantic(const std::string& text, SemanticColor color) const {
    switch (color) {
        case SemanticColor::FrameHeaderRed:
            return "\033[31m" + text + "\033[0m";
        case SemanticColor::CategoryHeaderOrange:
            return "\033[38;5;208m" + text + "\033[0m";
        case SemanticColor::NicknameBlack:
            return "\033[30m" + text + "\033[0m";
    }
    return text;
}

} // namespace itp::ast_ops
