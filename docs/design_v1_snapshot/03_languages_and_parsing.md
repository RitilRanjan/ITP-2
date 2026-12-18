# 03. Dual-Language Model, Command Matching, Lexer & Earley Parsing

This document details how raw REPL input is split into words, matched against command syntaxes, lexed in `Name` vs `Definition` mode, and parsed into a unique `ParseTree` before translation to the **Low-Level ZFC Language**.

## 1. Tokenization & Pre-Defined CFG

### UTF-8 Word & Symbol Splitting Rules
- **Input boundary:** Newline (`\n`) terminates a REPL command.
- **Identifier/number words:** Contiguous `[a-zA-Z0-9_]+` sequences (letters, digits, and underscore `_`) form single tokens.
- **Special symbols & whitespace:** Whitespace/tabs separate tokens and are discarded; **every** other ASCII symbol (e.g., `(`, `)`, `"`, `,`) becomes its own single-character token.
- **Unicode (multi-byte UTF-8):** Every multi-byte Unicode character (e.g., Greek letters, `∀`, `∃`, `ε`, `ι`, `¬`, `∧`, `∨`, `⇒`, `⇔`, `⊤`, `⊥`) is always emitted as its own separate token.

### Pre-Defined CFG Production Rules
Start symbol: `P`. Non-terminals: `P` (Start), `T` (Term), `V` (Variable), `F` (1st-Order Formula), `PF` (Propositional Formula).
1. `P -> T | F | PF`
2. `T -> V | ( T ) | ε V F | ι V F`
3. `F -> ¬ F | F ∨ F | F ∧ F | F ⇒ F | F ⇔ F | ( F ) | ∀ V F | ∃ V F | ⊤ | ⊥`
4. `PF -> ( PF ) | PF ∧ PF | PF ∨ PF | PF ⇒ PF | PF ⇔ PF | ¬ PF | ⊤ | ⊥`

Defining a new variable, term, 1st-order formula, or propositional variable adds a rule with `V`, `T`, `F`, or `PF` on the LHS respectively and the newly defined object on the RHS.

---

## 2. Class Diagram: 9 Placeholder Types & Validation

Placeholders enable user-defined functions, relations, and variadic patterns (e.g., finite sets of size $n$) in arbitrary notation (prefix, infix, mixfix).

```mermaid
classDiagram
    class PlaceholderObject {
        <<abstract>>
        -String id
        +getTargetNonTerminal() NonTerminalSymbol
    }

    class TypedPlaceholder {
        -PlaceholderCategory category
        -bool isDistinctPerRepetition
    }

    class PlaceholderCategory {
        <<enumeration>>
        Term
        Variable
        Formula
        NonVarTerm
    }

    class RepetitionPlaceholder {
        -List~Symbol~ pattern
        -NonTerminalSymbol recursiveNonTerminal
        +generateRecursiveAndNullRules() List~ProductionRule~
    }

    class DefinitionValidator {
        +validate(NameSpec, DefSpec) ValidationResult
        -checkNoNestedRepetitions()
        -checkNameVarPlaceholdersInDef()
    }

    class IPriorityPromptProvider {
        <<interface>>
        +requestDistinctPriority(String duplicateName, Set~int~ usedPriorities) int
    }

    PlaceholderObject <|-- TypedPlaceholder : 4 Standard + 4 Distinct = 8
    PlaceholderObject <|-- RepetitionPlaceholder : 9th Type (Recursive + Null Rule)
    TypedPlaceholder --> PlaceholderCategory
    DefinitionValidator ..> PlaceholderObject : enforces invariants
```

> **Placeholder Invariants Enforced by `DefinitionValidator`:**
> 1. **No nested repetitions:** `RepetitionPlaceholder` cannot contain another `RepetitionPlaceholder` in `Name` or `Definition`.
> 2. **Variable placeholder asymmetry:** A `VariablePlaceholder` in `Definition` need *not* appear in `Name` (triggers fresh variable prompt during expansion), **but** a `VariablePlaceholder` in `Name` *must* appear in `Definition`.

---

## 3. Class Diagram: Command Syntax Matching & Dual-Mode Lexer

```mermaid
classDiagram
    class WordSplitter {
        +split(String line) List~String~
    }

    class CommandRegistry {
        -Map~String, CommandDescriptor~ commands
        +register(CommandDescriptor)
        +findByName(String cmdName) CommandDescriptor
    }

    class CommandDescriptor {
        -String commandName
        -List~SyntaxPattern~ syntaxes
        +createCommand(MatchedArgs) ICommand
    }

    class SyntaxPattern {
        -List~ArgumentSlot~ slots
        +match(List~String~ words) Optional~MatchedArgs~
    }

    class ArgumentSlot {
        <<abstract>>
    }
    class SimpleSlot {
        -int wordCount
        -SimpleType kind
    }
    class NameSlot {
        <<variable length, quoted if >1 word>>
    }
    class DefinitionSlot {
        <<variable length, unquoted, max 1 per syntax>>
    }

    ArgumentSlot <|-- SimpleSlot
    ArgumentSlot <|-- NameSlot
    ArgumentSlot <|-- DefinitionSlot

    class Lexer {
        +lexName(List~String~ words, IGrammarReader, IGrammarWriter) LexedNameResult
        +lexDefinition(List~String~ words, IGrammarReader) TokenStream
    }

    CommandRegistry *-- CommandDescriptor
    CommandDescriptor *-- "1..*" SyntaxPattern
    SyntaxPattern *-- ArgumentSlot
    Lexer ..> CommandDescriptor : processes Name & Definition args
```

### Sequence Diagram: REPL Input $\to$ Syntax Match $\to$ Lexer $\to$ Earley Parser

```mermaid
sequenceDiagram
    actor User
    participant Split as WordSplitter
    participant Match as SyntaxPattern
    participant Lex as Lexer
    participant Gram as Active GrammarRegistry
    participant Earley as EarleyParser

    User->>Split: Raw command line
    Split-->>Match: vector~string~ words
    Match->>Match: Match words[0] & unique SyntaxPattern
    opt Command has Name argument
        Match->>Lex: lexName(nameWords)
        Lex->>Gram: Register any unused words as Terminals
        Lex->>Gram: Add rule (LHS -> nameRHS, priority=0)
    end
    opt Command has Definition argument
        Match->>Lex: lexDefinition(defWords)
        alt Unused word found
            Lex-->>User: Throw "undefined primitive"
        else All words known
            Lex-->>Earley: TokenStream
            Earley->>Gram: Read CFG (rules, terminals, non-terminals)
            Earley-->>Match: Unique ParseTree
        end
    end
```

---

## 4. Class Diagram: Aycock–Horspool Earley Parser & Parse Tree Nodes

```mermaid
classDiagram
    class GrammarRegistry {
        -Set~TerminalSymbol~ terminals
        -Set~NonTerminalSymbol~ nonTerminals
        -List~ProductionRule~ rules
        -Set~Pair~RuleId, int~~ nonVarTermPositions
        +addTerminal(TerminalSymbol)
        +addRule(ProductionRule)
        +getRulesFor(nonTerminal)
        +isBareVarDisallowed(RuleId, int rhsIndex) bool
    }

    class ProductionRule {
        -NonTerminalSymbol lhs
        -List~Symbol~ rhs
        -int priority
        +getPriority() int
    }

    class IDisambiguationPolicy {
        <<interface>>
        +selectWinner(List~DerivationCandidate~ candidates) DerivationCandidate
    }

    class PriorityLeftAssocPolicy {
        <<Higher priority = broken later (deeper in tree)>>
        <<Tie-breaker = longest left operand>>
        +selectWinner(List~DerivationCandidate~ candidates) DerivationCandidate
    }

    class AycockHorspoolEarleyParser {
        -IDisambiguationPolicy disambiguator
        +parse(List~TerminalSymbol~ tokens, IGrammarReader) Node
        -predict()
        -scan()
        -completeAndDisambiguate()
        -buildParseTree(TrackedRuleSequence) Node
    }

    class Node {
        <<abstract>>
        -RuleId ruleId
        +accept(INodeVisitor)
        +copy() Node*
        +operator<(Node other) bool
    }

    class InternalNode {
        -List~Node*~ children
        -InternalType type
    }

    class InternalType {
        <<enumeration>>
        Term
        FirstOrderFormula
        PropositionalFormula
    }

    class Skolem {
        <<abstract>>
    }

    class SkolemFunction {
        -List~Node*~ args
    }

    class LeafNode {
        -SymbolId symbolId
        -LeafType type
    }

    class LeafType {
        <<enumeration>>
        Constant
        Variable
        PropositionalVariable
        Other
    }

    IDisambiguationPolicy <|.. PriorityLeftAssocPolicy
    AycockHorspoolEarleyParser --> IDisambiguationPolicy : resolves ambiguity at completion
    AycockHorspoolEarleyParser ..> GrammarRegistry : reads via IGrammarReader
    GrammarRegistry *-- ProductionRule
    AycockHorspoolEarleyParser ..> Node : produces
    Node --> ProductionRule : references by RuleId
    Node <|-- InternalNode
    Node <|-- Skolem
    Skolem <|-- LeafNode
    Skolem <|-- SkolemFunction
    InternalNode --> InternalType
    LeafNode --> LeafType
```

---

### Notes on the Unified `Node` Tree (Low-Level Language)
- **No separate ZFC AST:** Placeholder objects exist only in the High-Level Language / CFG definition phase. Once parsed by Earley, the `Node` tree (`InternalNode` / `LeafNode` + `RuleId` + `SymbolId`) **is** the Low-Level Language representation used by `Environment`, `DefinitionExpander`, and the `Prover`.
- **`LeafType::Other`:** Contains special symbols (`⊤`, `⊥`, `∀`, `∃`, `∈`, `=`, `∨`, `∧`, `⇒`, `⇔`, `(`, `)`) and all terminal symbols registered while lexing `Name` arguments.
- **Interning:** `LeafNode` stores a `SymbolId` (referencing `SymbolRegistry` in `Environment`) rather than duplicating strings.
