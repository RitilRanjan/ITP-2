# 00. Master Architecture Handoff (Zero-Context Entry Point)

This document is the **single self-contained starting point** for implementing the **ZFC Interactive Theorem Prover (C++ Terminal Edition)** in a fresh session with zero prior conversation context.

---

## 1. Project Motivation & Scope
- **Goal:** Build a holistic, beginner-friendly ZFC Interactive Theorem Prover in **C++** designed for pure mathematics students and teachers—working closer to how mathematicians think on paper rather than forcing type-theory idioms.
- **Current Phase:** **Terminal (REPL) Version** with complete LLD (`01`–`10`) finalized. A future **Website / Web UI** is planned once the C++ engine is working; therefore all UI-dependent behavior (prompts, colored rendering, persistence, swap storage) is strictly decoupled via **Dependency Inversion (DIP)** interfaces.
- **Note on `legacy/`:** Do not modify or depend on `legacy/` unless explicitly asked to inspect a specific legacy feature.

---

## 2. Document Index (`docs/design/`)

| File | Scope |
|---|---|
| **[01_system_overview.md](01_system_overview.md)** | Module & compile-time dependency DAG, SOLID overview, end-to-end data-flow pipeline |
| **[02_repl_and_app_state.md](02_repl_and_app_state.md)** | `Application`, `AppContext`, `ProofLog`, REPL lifecycle state machine, command execution sequence |
| **[03_languages_and_parsing.md](03_languages_and_parsing.md)** | UTF-8/symbol splitting rules, Predefined CFG (`P,T,U,V,F,PF`), 9 placeholders, `SyntaxPattern`, dual-mode `Lexer`, `AycockHorspoolEarleyParser` (priority + longest-left-operand tie-breaker), `Node` (`InternalNode` / `Skolem` / `LeafNode` / `SkolemFunction`) |
| **[04_environment_and_stack.md](04_environment_and_stack.md)** | Vector-backed `EnvironmentStack`, `GlobalSymbolTable`, `GlobalGrammarTable` (`std::map<ProductionRule, RuleId>` + `vector<MapIterator>`), stack-indexed rollback, priority update sequence |
| **[05_definition_expander.md](05_definition_expander.md)** | AST-to-AST `DefinitionExpander`, `ExpansionMatch`, bounded `RepetitionPlaceholder` enumeration, `IPlaceholderPromptProvider`, bidirectional `ICaptureChecker` |
| **[06_ast_operations.md](06_ast_operations.md)** | `INodeVisitor` services: `TreePrinter`, `TreeVisualizer` (2D height-from-leaf layout), `StatePrinter`, `TreeMetrics`, `VariableAnalyzer` (4 precomputed sets), `Substitutor` (capture checks), `AstComparator`, `SubstitutionMatcher`, `PropositionalAbstractor`, `TruthTableChecker`, `GentzenSequentChecker` |
| **[07_prover_deductive_and_zfc.md](07_prover_deductive_and_zfc.md)** | `DeductiveSystem` (`E1`–`E3`, `Q1`–`Q2`, `PC1`/`PC2` subsuming MP), `ZfcAxiomSystem` (9 ZFC axioms/schemas), `SchemaInstantiator`, `AutoProver` |
| **[08_resolution_and_paramodulation.md](08_resolution_and_paramodulation.md)** | Prenex CNF/DNF pipeline, Skolemization, MGU unification, `ResolutionProver`, `ResolutionRefutationProver`, `ParamodulationProver`, `ProofBudget` (`maxSteps`, `timeout`) |
| **[09_commands_and_persistence.md](09_commands_and_persistence.md)** | Complete catalog of all **53 REPL commands**, syntax disambiguation rules, `IUserPromptService`, `.zfch` text history format, `.zfcstate` `"ZFC1"` binary snapshot format |
| **[10_undo_redo_and_recycle_bin.md](10_undo_redo_and_recycle_bin.md)** | `CommandHistory` + `unsigned int cursor`, `PermanentRecycleBin` (`std::deque`), `TempRecycleBin`, `ISwapStorage` (`swap x` / `restore x`), `UndoRedoManager` |

*(An earlier v1 architecture snapshot is archived in `docs/design_v1_snapshot/` for reference only.)*

---

## 3. Recommended CMake Target Layout (Compiler-Enforced SOLID)
To prevent header/dependency spaghetti, enforce the DAG from `01_system_overview.md` at compile time using separate CMake targets with separated `include/` (public interfaces) and `src/` (private implementations):

1. `itp_ast` — `Node`, `InternalNode`, `Skolem`, `LeafNode`, `SkolemFunction`, `INodeVisitor` (zero dependencies)
2. `itp_env` — `EnvironmentStack`, `Environment`, `GlobalSymbolTable`, `GlobalGrammarTable`, `IEnvironmentReader`, `IGrammarReader` (depends on `itp_ast`)
3. `itp_ast_ops` — `TreePrinter`, `TreeVisualizer`, `StatePrinter`, `VariableAnalyzer`, `Substitutor`, `AstComparator`, `SubstitutionMatcher`, `PropositionalAbstractor`, `TruthTableChecker`, `GentzenSequentChecker` (depends on `itp_ast`, `itp_env`)
4. `itp_parser` — `WordSplitter` (UTF-8), `SyntaxPattern`, `Lexer`, `AycockHorspoolEarleyParser`, `PriorityLeftAssocPolicy` (depends on `itp_ast`, `itp_env`)
5. `itp_expander` — `DefinitionExpander`, `SchemaInstantiator`, `ICaptureChecker` (depends on `itp_ast`, `itp_env`, `itp_ast_ops`)
6. `itp_prover` — `DeductiveSystem` (`E1`–`E3`, `Q1`–`Q2`, `PC1`–`PC2`), `ZfcAxiomSystem` (9 axioms), `AutoProver`, `FormulaNormalizer`, `Skolemizer`, `MguFinder`, `ResolutionProver`, `ResolutionRefutationProver`, `ParamodulationProver` (depends on `itp_ast`, `itp_env`, `itp_ast_ops`)
7. `itp_commands` — `CommandRegistry`, 53 `ICommandHandler`s, `UndoRedoManager`, `CommandHistory`, `PermanentRecycleBin`, `TempRecycleBin`, `IStatePersistence`, `IHistoryPersistence`, `ISwapStorage` (depends on all core libraries above via abstract interfaces)
8. `itp_cli` — Terminal `main()`, `AnsiColorFormatter`, `CliUserPromptService`, file-backed persistence/swap implementations (depends on `itp_commands`)

---

## 4. Critical Invariants & Implementation Order

### Top Cross-Cutting Invariants (Do Not Violate)
1. **No Raw Dangling Pointers or Stale `LeafNode` Types:** `Node` holds `RuleId`; `LeafNode` holds only `SymbolId` (`0..5` reserved for `P, T, U, V, F, PF`; excluded from `nicknameToId`). `SymbolKind` is always read from `GlobalSymbolTable`. `GlobalGrammarTable::updatePriority` always re-anchors `ruleById[ruleId]` after `std::map` re-insertion.
2. **Round-Trip AST Preservation:** Stored ASTs always keep parenthesis nodes `( T )`, `( F )`, `( PF )` so pretty-printing round-trips accurately. Only `AstComparator` and axiom matchers unwrap parentheses as a non-mutating read-only view.
3. **Deduction & Quantification Soundness:** Variables created by `∃`-`intro` are `AssumedVariable` (never mutated from `NaturalVariable`), local assumptions (`imply` / `contra`) track `assumedFreeVars`, and substitution checks all 5 capture/merge conditions (`substituteVar*`, `substituteFreeVarWithTerm`) plus bidirectional macro capture (`DefinitionExpander`).
4. **Reversibility & Bounds Safety:** `CommandHistory::cursor` guards against underflow (`0`) and overflow (`size`). `PermanentRecycleBin` uses `std::deque` for $O(1)$ top undo/redo and bottom disk `swap`/`restore`.

### Suggested Implementation Phases (Inside-Out + TDD)
- **Phase 1:** `itp_ast` + `itp_env` (Root environment initialization with `P,T,U,V,F,PF` & LIFO rollback unit tests)
- **Phase 2:** `itp_parser` (UTF-8 tokenizer, `SyntaxPattern`, dual-mode `Lexer`, Aycock–Horspool Earley + priority/longest-left-operand tests)
- **Phase 3:** `itp_ast_ops` + `itp_expander` (`VariableAnalyzer`, `TreePrinter`, `TreeVisualizer`, `Substitutor`, `DefinitionExpander`, `SchemaInstantiator`)
- **Phase 4:** `itp_prover` (`E1`–`Q2`, `PC1`/`PC2`, 9 ZFC axioms, `AutoProver`, Prenex CNF/DNF, Skolemization, MGU, Resolution Refutation, Paramodulation)
- **Phase 5:** `itp_commands` + `itp_cli` (53 commands, `UndoRedoManager`, `.zfcstate` binary persistence, `.zfch` history, `ISwapStorage`, `StatePrinter`, REPL loop)

### Current Implemented Modules (`src/` + `CMakeLists.txt` `itp_core`)
- `src/lexer.h/.cpp` — UTF-8 splitter, dual-mode lexer, `symbol`, `production_rule`, global tables
- `src/AST.h/.cpp` — `node`/`Internal`/`leaf`, `ast_table`, `var_table`, printing, 2D tree layout, capture-checked substitution, occurrence matching
- `src/Environment.h/.cpp` — `environment` (with `assumed_vars`), `precompute()` (`P, T, U, V, F, PF`, `=`, `∈`), `add_rule`, stack lifecycle (`init_root_env`, `is_proven_anywhere`, `push_mission_env`, `rollback_to_sizes`, `pop_active_env`, `mark_proven_and_cascade`, `has_dependents_after`, `unprove_everywhere`, `update_rule_priority`)
- `src/parser.h/.cpp` — Aycock–Horspool Earley parser, priority & longest-left-operand extraction, post-chart repeated-placeholder pruning (`unwrap = false`), `origin_placeholder` population
- `src/PropAbstraction.h/.cpp` — `prop_abstraction`, `is_tautology_truth_table`, `is_tautology_sequent`, `prop_to_cnf_sequent`, `fol_to_cnf_sequent`, `fol_to_cnf_clauses`
- `src/Prover.h/.cpp` — `axiom_E1`–`Q2`, `rule_QR`/`PC`/`PC1`/`PC2`, `zfc_extension`–`zfc_choice`, name dispatchers (`check_axiom`, `check_inference_rule`, `matches_any_axiom`)
- `src/DefinitionExpander.h/.cpp` — `register_repetition`, `register_macro`, `find_macro_occurrences`, `expand_macro_occurrence`, `expand_nth_macro`, `matches_unfolding`, `are_names_similar`, `instantiate_schema_nth`, `expand_prompt_handler`
- `src/NormalForms.h/.cpp` — `to_prenex_cnf`, `to_prenex_dnf`, `auto_prove` (axioms, safe quantifier stripping on $\Phi \Rightarrow \forall x\, \Psi$ / $\exists x\, \Phi \Rightarrow \Psi$ & CNF-equivalent disjunctions, `PC2` clause recursion)
- `src/RecycleBin.h/.cpp` — `PermanentRecycleBin`, `TempRecycleBin`, `RecycleRecord`, `HistoryRecord`, `SavedSlice`, `pop_active_env_recorded`, `mark_proven_and_cascade_recorded`, `undo_last_command`, `redo_next_command`
- `src/Persistence.h/.cpp` — `io_prompt_handler` / `cli_io_prompt_handler`, `list_saved_files`, `write_history_file`/`read_history_file` (`.zfch`), canonical little-endian `"ZFC1"` binary `save_state_file`/`load_state_file` (`.zfcstate` + `.md` companion summary), `swap_bottom_to_disk`/`restore_from_disk`
- `src/Commands.h/.cpp` — `command_context`, `game_runtime_state`, `parsed_command`, `parse_command_line`, `CmdTxGuard`, `get_registry()` (all implemented proof, schema `is`, `apply`, `print`, `state`, `priority`, `save`/`load`/`show`, `save_h`/`load_h`/`show_h`, `undo`/`redo`/`swap`/`restore`, `hint`, `help`/`guide` commands), `execute_command`, `run_repl`
- `src/GameMode.h/.cpp` & `games/` — Creative/Game startup routing (`run_app`), `.md` level loader (`parse_level_file`, `load_game_levels`), game/level menus, goal matching (`is_level_cleared`), `hint` command, disabled/locked command enforcement
- `src/main.cpp`, `tests/test_commands.cpp`, `tests/test_persistence.cpp` & `tests/test_gamemode.cpp` — Terminal REPL entrypoint and full command, persistence/undo & game mode test suites
