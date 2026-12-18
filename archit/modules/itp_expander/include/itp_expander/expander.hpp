#pragma once

#include "itp_ast/node.hpp"
#include "itp_ast/types.hpp"
#include "itp_env/interfaces.hpp"
#include <memory>
#include <unordered_map>
#include <vector>

namespace itp::expander {

class IPlaceholderPromptProvider {
public:
    virtual ~IPlaceholderPromptProvider() = default;
    virtual ast::SymbolId requestObjectNickname(ast::SymbolId placeholderId,
                                                ast::SymbolKind expectedKind,
                                                const env::IEnvironmentReader& env) = 0;
};

struct ExpansionMatch {
    std::vector<std::size_t> treePath;
    std::unordered_map<ast::SymbolId, const ast::Node*> standardBindings;
};

struct ExpandResult {
    std::unique_ptr<ast::Node> newAst;
    bool captureOccurred{false};
};

class DefinitionExpander final {
public:
    explicit DefinitionExpander(IPlaceholderPromptProvider* promptProvider = nullptr)
        : promptProvider_(promptProvider) {}

    std::vector<ExpansionMatch> findOccurrences(const ast::Node& target,
                                                ast::SymbolId macroId,
                                                const env::IEnvironmentReader& env) const;

    ExpandResult expandNthFromLeft(const ast::Node& target,
                                   ast::SymbolId macroId,
                                   std::size_t oneBasedIndex,
                                   const env::IEnvironmentReader& env) const;

private:
    IPlaceholderPromptProvider* promptProvider_;
};

class SchemaInstantiator final {
public:
    static bool areNamesSimilar(ast::SymbolId schemaId,
                                ast::SymbolId concreteId,
                                const env::IEnvironmentReader& env,
                                const env::IGrammarReader& grammar);

    static ExpandResult instantiateTheoremSchema(const ast::Node& provenSchemaFormula,
                                                 ast::SymbolId schemaId,
                                                 ast::SymbolId concreteId,
                                                 const env::IEnvironmentReader& env,
                                                 const env::IGrammarReader& grammar);
};

} // namespace itp::expander
