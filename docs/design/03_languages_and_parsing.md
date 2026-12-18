# 03. Dual-Language Model, Command Matching, Lexer & Earley Parsing

This document details how raw REPL input is split into words, matched against command syntaxes, lexed in `Name` vs `Definition` mode, and parsed into a unique `Node` tree (`InternalNode` / `LeafNode`).

## 1. Tokenization & Pre-Defined CFG

### UTF-8 Word & Symbol Splitting Rules
- **Input boundary:** Newline (`\n`) terminates a REPL command.
- **Identifier/number words:** Contiguous `[a-zA-Z0-9_]+` sequences (letters, digits, and underscore `_`) form single tokens.
- **Special symbols & whitespace:** Whitespace/tabs separate tokens and are discarded; **every** other ASCII symbol (e.g., `(`, `)`, `"`, `,`) becomes its own single-character token.
- **Unicode (multi-byte UTF-8):** Every multi-byte Unicode character (e.g., Greek letters, `∀`, `∃`, `ε`, `ι`, `¬`, `∧`, `∨`, `⇒`, `⇔`, `⊤`, `⊥`) is always emitted as its own separate token.

### Pre-Defined CFG Production Rules
Start symbol: `P`. Non-terminals: `P` (Start), `T` (Term), `U` (Non-Variable Term), `V` (Variable), `F` (1st-Order Formula), `PF` (Propositional Formula).
1. `P -> T | F | PF`
2. `T -> V | U | ( T ) | ε V F | ι V F`
3. `F -> ¬ F | F ∨ F | F ∧ F | F ⇒ F | F ⇔ F | ( F ) | ∀ V F | ∃ V F | ⊤ | ⊥ | T = T | T ∈ T`
4. `PF -> ( PF ) | PF ∧ PF | PF ∨ PF | PF ⇒ PF | PF ⇔ PF | ¬ PF | ⊤ | ⊥`

Defining a new variable, term/function macro, 1st-order formula/relation macro, or propositional variable adds a rule with `V`, `U`, `F`, or `PF` on the LHS respectively and the semi-reduced `Name` on the RHS (`Variable` $\to$ `V`, `Term` $\to$ `T`, `Formula` $\to$ `F`, `NonVarTerm` $\to$ `U`). Creating any of the 8 non-repetition placeholders adds `V -> <id>`, `T -> <id>`, `F -> <id>`, or `U -> <id>`.
- **Recursive Macros:** Because `Name` registers its production rule before `Definition` is parsed, inductive/recursive macros (e.g., Peano addition) are natively supported—Aycock–Horspool Earley handles left/right/self-recursion without infinite loops.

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
        +generateLeftRecursiveAndNullRules() List~ProductionRule~
    }

    class DefinitionValidator {
        +validate(NameSpec, DefSpec) ValidationResult
        -checkNoNestedRepetitions()
        -checkNameVarPlaceholdersInDef()
    }

    class IUserPromptService {
        <<interface, see 09_commands_and_persistence.md>>
        +requestPriority(duplicateName, usedPriorities) float
    }

    PlaceholderObject <|-- TypedPlaceholder : 4 Standard + 4 Distinct = 8
    PlaceholderObject <|-- RepetitionPlaceholder : 9th Type (Recursive + Null Rule)
    TypedPlaceholder --> PlaceholderCategory
    DefinitionValidator ..> PlaceholderObject : enforces invariants
```

> **Placeholder Invariants Enforced by `DefinitionValidator`:**
> 1. **No nested repetitions:** `RepetitionPlaceholder` cannot contain another `RepetitionPlaceholder` in `Name` or `Definition`.
> 2. **Variable placeholder asymmetry:** A `VariablePlaceholder` in `Definition` need *not* appear in `Name` (triggers fresh variable prompt during expansion), **but** a `VariablePlaceholder` in `Name` *must* appear in `Definition`.
> 3. **Distinct placeholder scoping:** `Distinct` placeholders (`cdv, cdt, cdu, cdf`) may **only** be used inside a `RepetitionPlaceholder` pattern—never outside of one.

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
    participant Gram as GlobalGrammarTable
    participant Earley as AycockHorspoolEarleyParser

    User->>Split: Raw command line
    Split-->>Match: vector~string~ words
    Match->>Match: Match words[0] & unique SyntaxPattern
    opt Command has Name argument
        Match->>Lex: lexName(nameWords)
        Lex->>Gram: Register unused words as Other symbols
        Lex->>Gram: Add rule (LHS -> semiReducedRHS, priority=0.0f; prompt if duplicate)
    end
    opt Command has Definition argument
        Match->>Lex: lexDefinition(defWords)
        alt Unused word found
            Lex-->>User: Throw "undefined primitive"
        else All words known
            Lex-->>Earley: TokenStream (strip & record RepetitionPlaceholder positions if any)
            Earley->>Gram: Read CFG via IGrammarReader
            Earley-->>Match: Unique Node Tree (re-attach RepetitionPlaceholders)
        end
    end
```

---

## 4. Class Diagram: Aycock–Horspool Earley Parser & Parse Tree Nodes

```mermaid
classDiagram
    class GrammarRegistry {
        <<see GlobalGrammarTable in 04_environment_and_stack.md>>
        +findRulesByLhs(SymbolId lhs) IteratorRange
        +getRule(RuleId) ProductionRule
    }

    class ProductionRule {
        -SymbolId lhs
        -List~SymbolId~ rhs
        -float priority
        +operator<(ProductionRule other) bool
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

    class EarleyState {
        +size_t rule_id
        +size_t dot
        +size_t start
    }

    class BackEdge {
        +EdgeKind kind
        +size_t prev_k
        +size_t prev_idx
        +size_t extra
    }

    class EdgeKind {
        <<enumeration>>
        Scan
        NullJump
        Complete
    }

    class EarleyParserContext {
        -vector~vector~EarleyState~~ chart
        -vector~unordered_map~EarleyState, size_t~~ state_index
        -vector~unordered_map~size_t, vector~size_t~~~ waiters
        -vector~vector~vector~BackEdge~~~ edges
        -vector~unordered_map~Pair~size_t, size_t~, vector~size_t~~~ completed
        -unordered_map~SpanKey, u_pn~ memo
        -set~SpanKey~ active_spans
        +run_earley(start_symbol)
        +predict_for(sym, k)
        +extract_best_span(lhs, start, end) u_pn
        +find_best_path(k, idx, path_memo) ChosenPath
    }

    class AycockHorspoolEarleyParser {
        -IDisambiguationPolicy disambiguator
        +parse_tokens(tokens, spaces, start_symbol) u_pn
        +parse_definition(input, start_symbol) u_pn
        +ast_to_string(node*) string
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
        RepetitionPlaceholder
    }

    class Skolem {
        <<abstract>>
    }

    class SkolemFunction {
        -List~Node*~ args
    }

    class LeafNode {
        -SymbolId symbolId
    }

    class SymbolKind {
        <<enumeration, stored in GlobalSymbolTable>>
        Constant
        NaturalVariable
        AssumedVariable
        PropositionalVariable
        Other
        TermPlaceholder
        VariablePlaceholder
        FormulaPlaceholder
        NonVarTermPlaceholder
        DistinctTermPlaceholder
        DistinctVariablePlaceholder
        DistinctFormulaPlaceholder
        DistinctNonVarTermPlaceholder
    }

    IDisambiguationPolicy <|.. PriorityLeftAssocPolicy
    AycockHorspoolEarleyParser --> IDisambiguationPolicy : resolves ambiguity at completion
    AycockHorspoolEarleyParser *-- EarleyParserContext
    EarleyParserContext *-- EarleyState
    EarleyParserContext *-- BackEdge
    BackEdge --> EdgeKind
    AycockHorspoolEarleyParser ..> GrammarRegistry : reads via IGrammarReader
    GrammarRegistry *-- ProductionRule
    AycockHorspoolEarleyParser ..> Node : produces
    Node --> ProductionRule : references by RuleId
    Node <|-- InternalNode
    Node <|-- Skolem
    Skolem <|-- LeafNode
    Skolem <|-- SkolemFunction
    InternalNode --> InternalType
    LeafNode ..> SymbolKind : inferred via SymbolId
```

---

### Notes on the Unified `Node` Tree (High-Level Templates & Low-Level Language)
- **No extra node classes:** `SymbolKind` (13 leaf-relevant variants including `NaturalVariable` / `AssumedVariable` + 4 standard placeholders + 4 distinct placeholders) and `InternalType` (4 variants: `Term`, `FirstOrderFormula`, `PropositionalFormula`, `RepetitionPlaceholder`) represent both concrete Low-Level formulas and Macro `Definition` ASTs. `LeafNode` stores only `SymbolId`; its `SymbolKind` is always inferred dynamically from `GlobalSymbolTable`.
- **Placeholder CFG rules:** Creating any of the 8 non-repetition placeholders adds a rule `T -> <id>`, `V -> <id>`, `F -> <id>`, or `U -> <id>` in the active `Environment` so `Definition` arguments parse directly into `Node` trees.
- **RepetitionPlaceholder in `Definition`:** Because a `RepetitionPlaceholder`'s pattern may be an incomplete/infix fragment (e.g., `∨ y = x_i`), its token positions in `Definition` are recorded and removed prior to Earley parsing, then re-attached as children of the surrounding `InternalNode`s afterward (provided the remaining tokens form a valid parse; gibberish macro definitions can never be proven by the ZFC/deductive kernel).
- **Function & Relation Macros:** Defined via `def_f` / `def_r`; called `Term` / `FirstOrderFormula` when arity is 0 (no placeholders in `Name`), or `Schema` when `Definition` is empty.
- **`SymbolKind::Other`:** Contains special symbols (`⊤`, `⊥`, `∀`, `∃`, `∈`, `=`, `∨`, `∧`, `⇒`, `⇔`, `(`, `)`) and all terminal symbols registered while lexing `Name` arguments.
- **Interning:** `LeafNode` stores a `SymbolId` (referencing `GlobalSymbolTable`) rather than duplicating strings.

### Exact Earley Parsing & Extraction Algorithm (Reconstruction Guide)
1. **Chart & O(1) Waiters:** `chart[k]` is a FIFO vector paired with `state_index[k]` for $O(1)$ deduplication. When `add_state` adds `(rule_id, dot, start)` with non-terminal `RHS[dot]`, it registers `idx` in `waiters[k][RHS[dot]]`.
2. **Predict (`predict_for(sym, k)`):**
   - For `sym == V` (all rules are terminal-first), jumps directly to `rule_map.lower_bound({V, {tokens[k]}})` in $O(\log |R|)$.
   - For all other non-terminals (`P, T, U, F, R`), iterates `rule_map.lower_bound({sym, {}})` across the contiguous `LHS == sym` range.
3. **Aycock–Horspool Nullable Jump:** Only `stype::R` is nullable ($O(1)$ check). Whenever `dot` sits before `sym` with `type == stype::R`, immediately advance to `dot + 1` in `chart[k]` via `BackEdge{NullJump, k, idx, null_rule_id}` (and skip zero-length `Complete` for `st.start == k` on `stype::R` to avoid duplicate edges).
4. **Complete:** Records `idx` in `completed[k][{LHS, start}]` and advances all items in `waiters[start][LHS]` to `chart[k]` via `BackEdge{Complete, start, w_idx, idx}`.
5. **Post-Chart Disambiguation (`extract_best_span(lhs, start, end)`):**
   - Guards against unit-rule cycles via `active_spans`, memoizes winning subtrees in `memo` (cloning via `copy_ast`, which preserves `origin_placeholder`).
   - Among cycle-free candidates in `completed[end][{lhs, start}]`, picks **minimum `priority`** (higher priority sits deeper in tree), breaking ties via `find_best_path()` (memoized DAG walk selecting lexicographically largest child `split_ends` = longest left operand).
   - Builds `Internal` (`rule_id`, `children`) and `Leaf` (`symbol_id`, `space`) nodes.
6. **Repeated-Placeholder Post-Chart Pruning & `origin_placeholder` (`parser.cpp` + `lexer.cpp`):**
   - `create_production_rule_RHS(parse_string, allow_distinct)` forbids `dv, du, dt, df` in `Name` rules (`allow_distinct = false`) and maps them to `V, U, T, F` in `cR` pattern rules (`allow_distinct = true`). Both `Name` rules and non-null `cR` rules record `rule_slot_placeholders[rule_id]` (the original placeholder `symbol_id` per RHS slot, or `-1`).
   - **Method 2 (post-chart `BackEdge` pruning):** Instead of carrying assignment maps inside Earley states, when `rule_needs_ph_check(rule_id)` is true (repeated placeholder or `stype::R` slot, e.g. $t_1 \neq t_1$ or $g(t_1\, r_1)$), `find_best_consistent_rec()` backtracks over `BackEdge` paths and calls `verify_children_placeholders()`, pruning any path where a regular placeholder (`pv/pu/pt/pf`) binds to unequal subtrees (`ast_equals(..., unwrap = false)`) inside or outside `cR`, or where a distinct placeholder (`dv/du/dt/df`) binds to unequal subtrees within the same repetition instance.
   - Upon constructing `root`, `extract_best_span` assigns `root->children[i]->origin_placeholder = slots[i]` (default `-1`), making macro placeholder recovery $O(|\text{children}|)$ during expansion.
