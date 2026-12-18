#pragma once

#include <cstdint>
#include <limits>

namespace itp::ast {

using SymbolId = std::uint32_t;
using RuleId = std::uint32_t;

inline constexpr SymbolId INVALID_SYMBOL_ID = std::numeric_limits<SymbolId>::max();
inline constexpr RuleId INVALID_RULE_ID = std::numeric_limits<RuleId>::max();

/// Reserved SymbolIds for predefined CFG non-terminals (excluded from nicknameToId).
namespace predefined_nt {
inline constexpr SymbolId P = 0;
inline constexpr SymbolId T = 1;
inline constexpr SymbolId U = 2;
inline constexpr SymbolId V = 3;
inline constexpr SymbolId F = 4;
inline constexpr SymbolId PF = 5;
inline constexpr std::uint32_t COUNT = 6;
} // namespace predefined_nt

enum class InternalType : std::uint8_t {
    Term,
    FirstOrderFormula,
    PropositionalFormula,
    RepetitionPlaceholder
};

enum class SymbolKind : std::uint8_t {
    PredefinedNonTerminal,
    Constant,
    NaturalVariable,
    AssumedVariable,
    PropositionalVariable,
    Other,
    // 4 standard placeholders
    TermPlaceholder,
    VariablePlaceholder,
    FormulaPlaceholder,
    NonVarTermPlaceholder,
    // 4 distinct-per-repetition placeholders
    DistinctTermPlaceholder,
    DistinctVariablePlaceholder,
    DistinctFormulaPlaceholder,
    DistinctNonVarTermPlaceholder,
    // 9th placeholder
    RepetitionPlaceholder,
    // Defined macros & schemas
    FunctionMacro,
    RelationMacro,
    Term,
    Formula,
    FunctionSchema,
    TermSchema,
    RelationSchema,
    FormulaSchema
};

inline bool isPlaceholderKind(SymbolKind k) noexcept {
    switch (k) {
        case SymbolKind::TermPlaceholder:
        case SymbolKind::VariablePlaceholder:
        case SymbolKind::FormulaPlaceholder:
        case SymbolKind::NonVarTermPlaceholder:
        case SymbolKind::DistinctTermPlaceholder:
        case SymbolKind::DistinctVariablePlaceholder:
        case SymbolKind::DistinctFormulaPlaceholder:
        case SymbolKind::DistinctNonVarTermPlaceholder:
        case SymbolKind::RepetitionPlaceholder:
            return true;
        default:
            return false;
    }
}

inline bool isProvableKind(SymbolKind k) noexcept {
    return k == SymbolKind::Formula || k == SymbolKind::FormulaSchema;
}

} // namespace itp::ast
