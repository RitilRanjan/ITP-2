#pragma once

#include <cstdint>
#include <string>

namespace itp::ast_ops {

enum class SemanticColor : std::uint8_t {
    FrameHeaderRed,
    CategoryHeaderOrange,
    NicknameBlack
};

/// Abstraction for colored output (DIP: decouples AST/State rendering from terminal ANSI codes).
class IColorFormatter {
public:
    virtual ~IColorFormatter() = default;
    virtual std::string formatToken(const std::string& token, int depthOrHeight) const = 0;
    virtual std::string formatSemantic(const std::string& text, SemanticColor color) const = 0;
};

class AnsiColorFormatter final : public IColorFormatter {
public:
    std::string formatToken(const std::string& token, int depthOrHeight) const override;
    std::string formatSemantic(const std::string& text, SemanticColor color) const override;
};

class PlainColorFormatter final : public IColorFormatter {
public:
    std::string formatToken(const std::string& token, int) const override { return token; }
    std::string formatSemantic(const std::string& text, SemanticColor) const override { return text; }
};

} // namespace itp::ast_ops
