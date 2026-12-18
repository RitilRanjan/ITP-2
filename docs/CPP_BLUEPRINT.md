# Antigravity ITP — C++ Paradigms, Globals & Complete Class Blueprint

This blueprint maps the finalized LLD (`docs/design/00`–`10`) into concrete C++ paradigms, application-level objects, free functions, and every class/struct/enum across the 8 layers—organized cleanly so you can implement one layer at a time without mental overload.

---

## 1. C++ Paradigms & Idioms Used

| Paradigm / Idiom | Where & Why It Is Used |
| :--- | :--- |
| **Interface-Based Polymorphism (Pure Virtual ABCs)** | `INodeVisitor`, `IAxiom`, `IInferenceRule`, `ICommandHandler`, `IEnvironmentReader`, `IGrammarReader`, `IColorFormatter`, `IUserPromptService`, `IStatePersistence`, `IHistoryPersistence`, `ISwapStorage`. Enforces **DIP** and **OCP** so modules depend on abstractions, never concrete CLI/file details. |
| **Visitor Pattern** | `Node::accept(INodeVisitor&)` decouples tree storage (`InternalNode`, `LeafNode`, `SkolemFunction`) from operations (`TreePrinter`, `TreeVisualizer`, `VariableAnalyzer`, `Substitutor`). |
| **Command Pattern + Registry** | Each of the 53 REPL commands implements `ICommandHandler` and registers with `CommandRegistry`—zero giant `switch` statements. |
| **RAII & Smart Pointers (`std::unique_ptr`)** | Owns AST nodes (`Node`), handlers, and polymorphic strategies cleanly without manual `delete` leaks. |
| **Stack-Indexed Arena + Handle IDs** | `SymbolId` (`vector` index) and `RuleId` (`vector<map::iterator>` index) replace raw pointers inside formulas, enabling $O(1)$ comparison and instant LIFO rollback on `Environment` pop. |
| **`std::optional` & `std::variant`** | `std::optional` for nullable returns (`lookupSymbol`, `findMGU`, `targetFormulaId`); `std::variant` for `RecycleRecord` payloads and `ArgumentSlot` kinds. |
| **Targeted STL Containers** | `std::unordered_map` / `unordered_set` ($O(1)$ nickname & proven checks), `std::map` + `vector<iterator>` ($O(\log n)$ CFG prefix queries with $O(1)$ ID lookup & safe priority updates), `std::deque` ($O(1)$ top undo/redo + bottom disk `swap`/`restore`). |
| **Scoped Constants (`constexpr`, `enum class`)** | Type-safe enums (`SymbolKind`, `InternalType`, `SemanticColor`) and compile-time constants (`PREDEFINED_P_ID = 0` .. `5`). |

---

## 2. Global Constants, Free Functions & Application-Scoped Objects

> **SOLID Note on Globals:** Instead of raw mutable global variables (which break testability and create hidden coupling), all long-lived runtime state is bundled inside **`AppContext`**, instantiated **once** in `main()` and passed by reference/interface.

### 2.1 Global `constexpr` Constants (`namespace itp::constants`)
| Name | Value / Type | Purpose |
| :--- | :--- | :--- |
| `SYM_P`, `SYM_T`, `SYM_U`, `SYM_V`, `SYM_F`, `SYM_PF` | `SymbolId` (`0`..`5`) | Fixed indices in `GlobalSymbolTable::entries` for predefined CFG non-terminals. |
| `DEFAULT_RULE_PRIORITY` | `float = 0.0f` | Default priority assigned to every newly created production rule. |
| `STATE_FILE_MAGIC` | `char[4] = "ZFC1"` | Magic header for versioned `.zfcstate` binary snapshots. |
| `STATE_FILE_VERSION` | `uint32_t = 1` | Format version number for forward-compatible deserialization. |

### 2.2 Global / Free Functions & Overloaded Operators
| Name | Location | Purpose |
| :--- | :--- | :--- |
| `operator==(const Node&, const Node&)` | `itp_ast_ops` | Structural equality check (unwrapping parentheses read-only via `AstComparator`). |
| `operator<(const Node&, const Node&)` | `itp_ast` | Total strict weak ordering on ASTs (`ruleId` first, then children / `symbolId`), enabling `std::set` of clauses in resolution. |
| `operator<(const ProductionRule&, const ProductionRule&)` | `itp_env` | Strict weak ordering by `(lhs, rhs, priority)` inside `GlobalGrammarTable::ruleToId`. |
| `main(int argc, char* argv[])` | `itp_cli` | Wires `AppContext` with concrete CLI services (`AnsiColorFormatter`, `CliUserPromptService`, file persistence/swap), initializes Root `Environment`, and runs `Application::runRepl()`. |

### 2.3 Application-Scoped ("Global") Objects Inside `AppContext`
| Object Name | Type | Purpose |
| :--- | :--- | :--- |
| `envStack` | `EnvironmentStack` | Owns the stack of `Environment` frames plus `GlobalSymbolTable` and `GlobalGrammarTable`. |
| `history` | `CommandHistory` | Stores reversible `HistoryRecord`s and the `unsigned int cursor` + `load_h` checkpoint. |
| `permBin` | `PermanentRecycleBin` | `std::deque` storing objects destroyed by normal/redo commands (plus disk swap metadata). |
| `tempBin` | `TempRecycleBin` | Stack storing objects destroyed by `undo` (cleared on any non-undo/redo command). |
| `proofLog` | `ProofLog` | Chronological log of verified proof steps and actions. |
| `prompts` | `std::unique_ptr<IUserPromptService>` | Abstracts all interactive user prompts (duplicate priority, unbound placeholders, confirmations, filenames). |
| `statePersistence` | `std::unique_ptr<IStatePersistence>` | Handles `save`, `show`, `load` in `program_states/`. |
| `historyPersistence` | `std::unique_ptr<IHistoryPersistence>` | Handles `save_h`, `show_h`, `load_h` in `history_files/`. |

---

## 3. Complete Class Catalog by Layer

---

### Layer 1: `itp_ast` (Core AST Data Model)

- **Type Aliases & Enums:**
  - `using SymbolId = uint32_t;` — Index into `GlobalSymbolTable::entries`.
  - `using RuleId = uint32_t;` — Index into `GlobalGrammarTable::ruleById`.
  - `enum class InternalType { Term, FirstOrderFormula, PropositionalFormula, RepetitionPlaceholder };`

#### `class Node` *(abstract)*
- **Purpose:** Base node of every parsed formula, term, macro template, and Skolemized clause.
- **Members:** `RuleId ruleId` (ID of the CFG production rule—or Skolem function ID—represented by this node).
- **Methods:** `virtual ~Node()`, `virtual void accept(INodeVisitor&) const = 0`, `virtual std::unique_ptr<Node> copy() const = 0`, `RuleId getRuleId() const`.

#### `class InternalNode : public Node`
- **Purpose:** Non-leaf tree node representing composite expressions or repetition blocks.
- **Members:** `std::vector<std::unique_ptr<Node>> children`, `InternalType type`.
- **Methods:** `accept()`, `copy()`, `getChildren()`, `getType()`.

#### `class Skolem : public Node` *(abstract)*
- **Purpose:** Common parent of `LeafNode` and `SkolemFunction`, allowing Skolemized terms to contain both leaves and nested Skolem functions uniformly.

#### `class LeafNode : public Skolem`
- **Purpose:** Terminal/identifier node; stores no string and no cached type (type is always inferred from `GlobalSymbolTable`).
- **Members:** `SymbolId symbolId`.
- **Methods:** `accept()`, `copy()`, `getSymbolId() const`.

#### `class SkolemFunction : public Skolem`
- **Purpose:** Auto-generated Skolem function node created during existential Skolemization (uses inherited `ruleId` as its Skolem ID).
- **Members:** `std::vector<std::unique_ptr<Node>> args`.
- **Methods:** `accept()`, `copy()`, `getArgs()`.

#### `class INodeVisitor` *(interface)*
- **Purpose:** Visitor interface separating tree traversal/operations from AST node classes.
- **Methods:** `visitInternal(const InternalNode&)`, `visitLeaf(const LeafNode&)`, `visitSkolemFunction(const SkolemFunction&)`.

---

### Layer 2: `itp_env` (Environments, Global Symbol Table & Grammar Table)

- **Enums & Value Structs:**
  - `enum class SymbolKind { Constant, NaturalVariable, AssumedVariable, PropositionalVariable, PredefinedNonTerminal, Other, TermPlaceholder, VariablePlaceholder, FormulaPlaceholder, NonVarTermPlaceholder, DistinctTermPlaceholder, DistinctVariablePlaceholder, DistinctFormulaPlaceholder, DistinctNonVarTermPlaceholder, FunctionMacro, Term, FunctionSchema, TermSchema, RelationMacro, Formula, RelationSchema, FormulaSchema };`
  - `struct SymbolEntry { std::string nickname; SymbolKind kind; std::optional<RuleId> definingRuleId; };` *(in `src/lexer.h`: `stype` splits function/relation objects into the 8 concrete variants `fm, tm, fs, ts, rm, fo, rs, fos` for $O(1)$ checks via `is_function_like`, `is_relation_like`, `is_schema_type`, `is_term_or_term_schema`, `is_formula_or_formula_schema`, and `is_provable_formula_symbol`).*
  - `struct VariableSummary { std::unordered_set<SymbolId> explicitFree, explicitBound, implicitFree, implicitBound; };`
  - `struct ProductionRule { SymbolId lhs; std::vector<SymbolId> rhs; float priority; bool operator<(const ProductionRule&) const; };`

#### `class IEnvironmentReader` *(interface)* / `class IGrammarReader` *(interface)*
- **Purpose:** Segregated read-only views for consumers (parser, AST ops, prover) so they cannot mutate lower frames.
- **Methods (`IEnvironmentReader`):** `lookupSymbol(nickname)`, `getSymbol(SymbolId)`, `getLongName(SymbolId)`, `getDefinition(SymbolId)`, `getVarSummary(SymbolId)`, `isFormulaProven(SymbolId)`, `getTargetFormulaId()`.
- **Methods (`IGrammarReader`):** `getRule(RuleId)`, `findRulesByLhs(SymbolId lhs)` (returns iterator range from `std::map`), `findDuplicates(SymbolId lhs, const std::vector<SymbolId>& rhs)`.

#### `class GlobalSymbolTable`
- **Purpose:** Single global interned symbol store supporting $O(1)$ lookup and LIFO rollback. *(Side note for post-completion benchmarking: `std::deque<SymbolEntry>` + `std::unordered_map<std::string_view, SymbolId>` is an alternative to avoid 2× string storage while keeping `string_view`s valid across `push_back`.)*
- **Members:** `vector<SymbolEntry> entries`, `unordered_map<string, SymbolId> nicknameToId`, `unordered_map<SymbolId, vector<string>> longNames`, `unordered_map<SymbolId, optional<unique_ptr<Node>>> macroDefinitions`, `unordered_map<SymbolId, VariableSummary> precomputedVars`.
- **Methods:** `insert(...)`, `popLast()`, `lookup(nickname)`, `get(SymbolId)`, `setDefinition(...)`, `setVarSummary(...)`, `rollbackTo(uint startSymbolIndex)`.

#### `class GlobalGrammarTable : public IGrammarReader`
- **Purpose:** Global ordered CFG rule repository supporting $O(\log n)$ range queries and safe priority updates.
- **Members:** `std::map<ProductionRule, RuleId> ruleToId`, `std::vector<std::map<ProductionRule, RuleId>::iterator> ruleById`.
- **Methods:** `insert(ProductionRule)`, `updatePriority(RuleId, float newPriority)` (erase via `ruleById[id]`, reinsert, re-anchor iterator), `popLast()`, `rollbackTo(uint startRuleIndex)`, `getRule(RuleId)`, `findRulesByLhs(SymbolId)`.

#### `class Environment`
- **Purpose:** Lightweight scoped proof frame slicing into the global tables.
- **Members:** `bool isRoot`, `optional<SymbolId> targetFormulaId`, `optional<SymbolId> parentFormulaId`, `uint startSymbolIndex`, `uint startRuleIndex`, `unordered_set<SymbolId> provenFolFormulaIds`, `unordered_set<SymbolId> assumedFreeVars`.
- **Methods:** `markProven(SymbolId)`, `unmarkProven(SymbolId)`, `isProvenLocally(SymbolId)`, `addAssumedFreeVar(SymbolId)`.

#### `class EnvironmentStack : public IEnvironmentReader`
- **Purpose:** Manages the non-empty `vector<Environment>` stack, root initialization (predefined symbols `P,T,U,V,F,PF` & ZFC/FOL rules), frame pushing, cascade popping on target proven, and rollback.
- **Members:** `vector<Environment> frames`, `GlobalSymbolTable symbolTable`, `GlobalGrammarTable grammarTable`.
- **Methods:** `activeFrame()`, `pushWithTarget(...)`, `popActive()` (returns popped data for recycle bin), `onTargetProven()` (cascade loop), `isFormulaProven(SymbolId)` (checks frames top-down), `restoreFrame(...)` (for `undo`).

---

### Layer 3: `itp_ast_ops` (AST Services, Rendering & Propositional Solvers)

- **Enums & Result Structs:**
  - `enum class SemanticColor { Red, Orange, Black, BracketDepth };`
  - `struct SubstResult { std::unique_ptr<Node> newAst; bool satisfiabilityMayChange; };`

#### `class IColorFormatter` *(interface)*
- **Purpose:** Abstracts color styling for CLI vs. future Web UI.
- **Methods:** `formatToken(string token, int depthOrHeight)`, `formatSemantic(string text, SemanticColor)`.

#### `class TreePrinter : public INodeVisitor`
- **Purpose:** Prints an AST as a single-line preorder string, cycling colors by bracket depth.
- **Members:** `IColorFormatter& formatter`, `const IEnvironmentReader& env`.
- **Methods:** `printPreorder(const Node&) -> string`.

#### `class TreeVisualizer : public INodeVisitor`
- **Purpose:** Renders any arbitrary-arity AST as a 2D tree colored by height-from-leaf.
- **Inner Struct:** `struct LayoutMetrics { int heightFromLeaf; int subtreeWidth; };`
- **Members:** `IColorFormatter& formatter`, `const IEnvironmentReader& env`.
- **Methods:** `renderTree2D(const Node&) -> string`, `computeMetrics(const Node&)`.

#### `class StatePrinter`
- **Purpose:** Implements the `state` command output (frames bottom-to-top, red index, orange non-empty headings, black nicknames, bracket-colored names/definitions).
- **Members:** `IColorFormatter& formatter`, `TreePrinter& treePrinter`.
- **Methods:** `renderEnvironmentStack(const EnvironmentStack&) -> string`.

#### `class TreeMetrics : public INodeVisitor`
- **Purpose:** Computes AST structural metrics (`subtreeSize(const Node&)`, `depth(const Node&)`).

#### `class VariableAnalyzer : public INodeVisitor`
- **Purpose:** Precomputes the 4 `VariableSummary` sets (`explicitFree`, `explicitBound`, `implicitFree`, `implicitBound`) in a single preorder pass (skipping self-references on recursive macros).
- **Methods:** `analyze(const Node&, const IEnvironmentReader&, optional<SymbolId> selfId) -> VariableSummary`.

#### `class Substitutor : public INodeVisitor`
- **Purpose:** Performs capture-checked variable and term substitutions, plus placeholder instantiation/abstraction.
- **Methods:**
  - `substituteFreeVarWithTerm(const Node& root, SymbolId targetVar, const Node& replacementTerm, const IEnvironmentReader&) -> SubstResult`
  - `substituteVarAll(root, oldVar, newVar, env) -> SubstResult`
  - `substituteVarFree(root, oldVar, newVar, env) -> SubstResult`
  - `substituteVarBound(root, oldVar, newVar, env) -> SubstResult`
  - `instantiatePlaceholders(unique_ptr<Node>& macroAst, const PlaceholderBindings&) -> void`
  - `abstractToPlaceholders(const Node& lowLevelAst, const ReverseBindings&) -> unique_ptr<Node>`

#### `class AstComparator`
- **Purpose:** Compares two ASTs for equality (`equals(a, b, bool unwrapParens)`), supporting non-mutating read-only parenthesis unwrapping.

#### `class SubstitutionMatcher`
- **Purpose:** Zero-allocation structural pattern matching for `E2`, `E3`, `Q1`, and `Q2` across both explicit leaves and macro definitions.
- **Inner Struct:** `struct VarPair { SymbolId x; SymbolId y; };`
- **Methods:** `matchesSimultaneousVarSubst(...)`, `findTermSubstitution(...)`.

#### `class PropositionalAbstractor` / `IPropTautologyChecker` / `TruthTableChecker` / `GentzenSequentChecker`
- **Purpose:** Converts 1st-order formulas to propositional form (mapping distinct atomic relations & quantified subformulas to distinct prop vars, and back) and checks validity via truth tables (`PC1`) or Gentzen sequent calculus (`PC2` + CNF/DNF matrix conversion).
- **Implemented C++ Module (`src/PropAbstraction.h/.cpp`):** `struct prop_abstraction` (RAII temp `stype::Pv` rollback), `to_propositional_form`, `is_tautology_truth_table`, `is_tautology_sequent`, `prop_to_cnf_sequent`, `fol_to_cnf_sequent`, `fol_to_cnf_clauses`.

---

### Layer 4: `itp_parser` (Tokenization, Syntax Matching, Lexing & Earley)

#### `class WordSplitter`
- **Purpose:** UTF-8-aware tokenizer keeping `[a-zA-Z0-9_]+` together, discarding whitespace/tabs, and splitting every special ASCII symbol and multi-byte UTF-8 character individually.
- **Methods:** `split(const std::string& line) -> std::vector<std::string>`.

#### `class ArgumentSlot` *(abstract)* & Subclasses `SimpleSlot`, `NameSlot`, `DefinitionSlot`
- **Purpose:** Declarative slot descriptors used by `SyntaxPattern` to match variable-length command arguments (quoted multi-word `Name`, unquoted `Definition`, fixed `Simple`).

#### `class SyntaxPattern` & `struct MatchedArgs`
- **Purpose:** Matches `vector<string>` tokens against one command syntax variant and extracts typed arguments.

#### `class Lexer`
- **Purpose:** Dual-mode lexer (`Name` mode registers new `Other` terminals + `ProductionRule`; `Definition` mode throws `"undefined primitive"` on unknown words and strips/records `RepetitionPlaceholder` positions).
- **Inner Struct:** `struct LexedNameResult { vector<SymbolId> rhs; vector<SymbolId> newTerminals; };`
- **Methods:** `lexName(...)`, `lexDefinition(...)`.

#### `class IDisambiguationPolicy` *(interface)* & `class PriorityLeftAssocPolicy`
- **Purpose:** Resolves Earley completion-time ambiguities (higher priority broken later/deeper; tie-breaker = longest left operand).

#### `class AycockHorspoolEarleyParser`
- **Purpose:** Parses token streams against `IGrammarReader` (supporting nullable $\varepsilon$-rules from `RepetitionPlaceholder` and recursive macros), tracking derivations on the go and building the unique `Node` tree (re-attaching stripped `RepetitionPlaceholder`s if any).
- **Inner Structs:** `EarleyItem`, `EarleyChart`, `DerivationCandidate`.
- **Methods:** `parse(...)`, `predict(...)`, `scan(...)`, `completeAndDisambiguate(...)`, `buildAst(...)`.

#### `class DefinitionValidator`
- **Purpose:** Enforces placeholder rules (no nested `RepetitionPlaceholder`s; every `VariablePlaceholder` in `Name` must appear in `Definition`).

---

### Layer 5: `itp_expander` (Macro Expansion & Schema Instantiation)

#### `struct ExpansionMatch`
- **Purpose:** Stores a matched subtree path, `int repetitionCount`, `standardBindings`, and per-instance `distinctBindings`.

#### `class IPlaceholderPromptProvider` *(interface)* & `class ICaptureChecker` *(interface)* / `CaptureChecker`
- **Purpose:** Prompts for unbound placeholders via DIP (`IUserPromptService`) and validates bidirectional macro capture (outer binder $\to$ macro free vars; macro internal binder $\to$ argument free vars).

#### `class IDefinitionExpander` *(interface)* & `class DefinitionExpander`
- **Purpose:** Pure AST-to-AST macro expansion (`fold`).
- **Methods:** `findOccurrences(...)`, `expandOccurrence(...)`, `expandNthFromLeft(...)`.
- **Implemented C++ Module (`src/DefinitionExpander.h/.cpp`):** `expand_prompt_handler` / `cli_expand_prompt_handler`, `expansion_match`, `register_repetition`, `register_macro` (storing raw `cR` definitions as strings to parse once during expansion), `find_macro_occurrences` (via `rule_id` + `origin_placeholder`), `expand_macro_occurrence` (unwrapping top-level `P` wrappers in `expand_match_subtree` so `T -> U` coalescing works cleanly), `expand_nth_macro`, and `matches_unfolding`.

#### `class SchemaInstantiator`
- **Purpose:** Verifies compatible signatures (`areNamesSimilar`) and instantiates proven Theorem Schemas (`is` command) while checking for capture on `implicitFree`. Implemented in `src/DefinitionExpander.h/.cpp` via `are_names_similar` and `instantiate_schema_nth`.

---

### Layer 6: `itp_prover` (Deductive System, ZFC Axioms & ATP)

- **Interfaces:** `class IAxiom { name(), matches(Node, IEnvironmentReader) }`, `class IInferenceRule { name(), entails(premises, conclusion, IEnvironmentReader) }`, `class IAutomatedProver { prove(proven, target, env, ProofBudget) }`.
- **Logical Axiom Classes (5):** `AxiomE1`, `AxiomE2`, `AxiomE3`, `AxiomQ1`, `AxiomQ2`.
- **Inference Rule Classes (4):** `RuleQR1` (`Φ ⇒ Ψ(y) ⊢ Φ ⇒ ∀x Ψ(x)`), `RuleQR2` (`Ψ(y) ⇒ Φ ⊢ ∃x Ψ(x) ⇒ Φ`), `RulePC1` (Truth Table), `RulePC2` (Gentzen Sequent Calculus).
- **ZFC Axiom Classes (9):** `ZfcExtensionAxiom`, `ZfcRegularityAxiom`, `ZfcSpecificationAxiom`, `ZfcPairingAxiom`, `ZfcUnionAxiom`, `ZfcPowerSetAxiom`, `ZfcInfinityAxiom`, `ZfcReplacementAxiom`, `ZfcChoiceAxiom`.
- **Orchestrators:**
  - `DeductiveSystem`: Holds `IAxiom` (`E1..Q2`) and `IInferenceRule` (`PC1, PC2`) registries.
  - `ZfcAxiomSystem`: Holds the 9 ZFC `IAxiom`s.
  - `AutoProver`: Implements `auto` (all axioms $\to$ safe quantifier stripping $\to$ `PC2` CNF clause decomposition).
- **Implemented Deductive, ZFC, PA, Normal-Form & Search Kernels (`src/Prover.h/.cpp`, `src/NormalForms.h/.cpp`, `src/GraphSearch.h/.cpp`):**
  - Free boolean predicate functions `axiom_E1`..`axiom_E3`, `axiom_Q1`, `axiom_Q2`, `rule_QR1`, `rule_QR2`, `rule_PC`/`rule_PC1`, `rule_PC2`, `zfc_extension`..`zfc_choice`, `pa_1`, `pa_2`, `pa_ind`, plus theory-scoped dispatchers `check_logical_axiom`, `check_zfc_axiom`, `check_pa_axiom`, `check_axiom`, `check_inference_rule`, and `matches_any_axiom`.
  - Normal forms & automated tactic in `src/NormalForms.h/.cpp`: `to_prenex_cnf`, `to_prenex_dnf`, and `auto_prove`.
  - Bounded dovetailing forward graph search in `src/GraphSearch.h/.cpp`: `GraphSearchConfig` (`time_limit_sec = 5.0`, `space_limit = 2500`, `locked_axioms`, `locked_rules`), `GraphSearchResult`, and `run_graph_search`.
- **ATP Pipeline (`rr` / `rrp`):**
  - `FormulaNormalizer` (`eliminateImplications`, `pushNegationsInward`, `alphaConvert`, `toPrenexCnf`, `toPrenexDnf`)
  - `Skolemizer` (creates `SkolemFunction`s, drops quantifiers)
  - `Unifier` & `MguFinder` (Robinson's MGU + `occursCheck`)
  - `ProofBudget` (`maxSteps`, `Duration timeout`) & `ProofResult`
  - `ResolutionProver`, `ResolutionRefutationProver`, `ParamodulationProver`.

---

### Layer 7: `itp_commands` (Commands, Undo/Redo, Recycle Bins & Persistence)

- **Interfaces (DIP):** `IUserPromptService`, `IStatePersistence`, `IHistoryPersistence`, `ISwapStorage`, `ICommandHandler`.
- **State & Reversibility Classes:**
  - `ProofLog` (`struct LogEntry`, `vector<LogEntry>`)
  - `RecycleRecord` (`std::variant<DestroyedEnvironment, DestroyedSymbolAndRule, ReplacedAstOrProvenState, PriorityChangeBatch>`)
  - `PermanentRecycleBin` (`std::deque<RecycleRecord> ramStack`, `uint swappedOutCount`, `pushTop`, `popTop`, `swapBottomToDisk`, `restoreFromDisk`)
  - `TempRecycleBin` (`std::stack<RecycleRecord>`, `push`, `pop`, `clear`)
  - `HistoryRecord` (`rawCommand`, `handler`, `deltaMetadata`)
  - `CommandHistory` (`vector<HistoryRecord>`, `uint cursor`, `uint loadHistoryCheckpoint`)
  - `UndoRedoManager` (`undo(AppContext&)`, `redo(AppContext&)`)
  - `CommandRegistry` (maps command names $\to$ `ICommandHandler`s, generates `help`/`guide`)
  - `AppContext` & `Application` (`runRepl()`, `executeLine()`).
- **Concrete `ICommandHandler` Classes (Grouped by Family):**
  - Creation: `CreateVarCmd` (`cv`), `CreatePlaceholderCmd` (`cpv/cpt/cpu/cpf/cdv/cdt/cdu/cdf`), `CreateRepetitionCmd` (`cR`), `DefineMacroCmd` (`def_f/def_r`)
  - Proofs: `UseAxiomCmd` (`ua`), `InferRuleCmd` (`ir`), `ApplyCmd` (`apply` / `apply2` / `apply3`), `EpsilonCmd` (`epsilon`), `IotaCmd` (`iota`), `AutoCmd` (`auto`), `GraphSearchCmd` (`search`), `ResolutionCmd` (`rr/rrp`)
  - Manipulation: `FoldCmd` (`fold`), `UnfoldCmd` (`unfold`), `InstantiateSchemaCmd` (`is`), `SubstTermCmd` (`st`), `SubstBoundCmd` (`cb`), `SubstAllCmd` (`ca`), `NormalFormCmd` (`cnf/dnf`), `SimplifyCmd` (`simp_l/simp_r`)
  - Scoping & Shortcuts: `MissionCmd` (`mission`), `ContraCmd` (`contra`), `ExitCmd` (`exit`), `IntroCmd` (`intro`), `DoubleNegCmd` (`neg+/neg-`), `ExtractConjDisjCmd` (`and/or`), `SplitCmd` (`split/iff`), `ChooseDisjCmd` (`left/right`), `ImplyCmd` (`imply`), `UnproveCmd` (`df`)
  - Admin & Persistence: `PriorityCmd` (`priority`), `PrintTreeCmd` (`print`), `StateCmd` (`state`), `StateIoCmd` (`save/show/load`), `HistoryIoCmd` (`save_h/show_h/load_h`), `UndoCmd` (`undo`), `RedoCmd` (`redo`), `SwapCmd` (`swap/restore`), `HelpCmd` (`help/guide`).
- **Implemented REPL Command Engine, Recycle Bins & Persistence (`src/Commands.h/.cpp`, `src/Environment.h/.cpp`, `src/RecycleBin.h/.cpp`, `src/Persistence.h/.cpp`):**
  - Environment stack lifecycle in `src/Environment.h/.cpp`: `init_root_env`, `is_proven_anywhere`, `push_mission_env`, `rollback_to_sizes`, `pop_active_env`, `mark_proven_and_cascade`, `has_dependents_after`, `unprove_everywhere`, `update_rule_priority`, `compute_dependency_info`, `compact_tables_reorganise` (plus `long_names` and pre-lexed `raw_macro_defs` in `src/AST.h/.cpp`).
  - Recycle bins & undo/redo in `src/RecycleBin.h/.cpp`: `PermanentRecycleBin`, `TempRecycleBin`, `RecycleRecord` (including `RecycleKind::DeletedObject` and tombstone-aware `SavedSymbolEntry`/`SavedRuleEntry`), `HistoryRecord`, `SavedSlice`, `undo_last_command`, `redo_next_command`.
  - Persistence & swap in `src/Persistence.h/.cpp`: `io_prompt_handler`/`cli_io_prompt_handler`, `list_saved_files`, `.zfch` text history (`write_history_file`/`read_history_file` with `# THEORY:` binding), canonical little-endian `"ZFC1"` binary snapshots (v3 with `is_deleted` tombstones, pre-lexed `raw_def` token pairs, `DeletedObject` records, and `v1`/`v2` backward compatibility; `save_state_file`/`load_state_file`, plus `<name>.md` companion summary), and disk swap (`swap_bottom_to_disk`/`restore_from_disk`).
  - Command registry & loop in `src/Commands.h/.cpp`: `command_context`, `game_runtime_state` (including `locked_commands`, `locked_axioms`, `locked_rules`), `parsed_command`, `parse_command_line`, `CmdTxGuard`, `execute_command`, `run_repl` supporting creation/proof/rewriting/scoping commands, `apply`, `apply2`, `apply3`, `iff`, `search`, `is`, `occ`, `print`, `state`, `priority`, `do`, `reorganise`, `save`/`show`/`load`, `save_h`/`show_h`/`load_h`, `undo`/`redo`, `swap`/`restore`, and `hint` (`tests/test_commands.cpp`, `tests/test_persistence.cpp`).
  - Game Mode in `src/GameMode.h/.cpp`: `GameLevel` (with `FormalTheory`, `locked_commands`, `locked_axioms`, `locked_rules`), `LevelGoalSpec`, `list_games`, `parse_level_file`, `load_game_levels`, `setup_game_level`, `is_level_cleared`, and `run_app` (`tests/test_gamemode.cpp`, plus 64 verified levels across `games/basics_of_itp`, `games/advanced_repl_commands`, `games/natural_number_game`, and `games/set_theory` in `tests/test_ported_games.cpp`).

---

### Layer 8: `itp_cli` (Terminal Frontend Adapters)

| Class / Entry | Implements | Purpose |
| :--- | :--- | :--- |
| `AnsiColorFormatter` | `IColorFormatter` | Outputs ANSI terminal escape codes for bracket depth, tree heights, and `state` colors (Red/Orange/Black). |
| `CliUserPromptService` | `IUserPromptService` | Interactive `std::cin`/`std::cout` prompts for duplicate priorities, unbound placeholders, confirmations, and filenames. |
| `BinaryStatePersistence` | `IStatePersistence` | Reads/writes canonical little-endian `"ZFC1"` binary `.zfcstate` files in `program_states/` (with `.md` LaTeX companion summaries). |
| `TextHistoryPersistence` | `IHistoryPersistence` | Reads/writes UTF-8 `.zfch` history files in `history_files/` (with `.md` LaTeX companion summaries). |
| `FileSwapStorage` | `ISwapStorage` | Appends/pops swapped `RecycleRecord` batches to/from a binary swap file on disk. |
| `main()` | Entry Point | Calls `precompute()` and `run_app(std::cin, std::cout, "games")` to launch Creative or Game mode (`src/main.cpp`). |
