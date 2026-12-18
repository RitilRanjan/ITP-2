# LLD v1 Snapshot — Summary & Architectural Decisions

This folder is a complete, self-contained snapshot of the **v1 Low-Level Design** prior to introducing a dedicated High-Level Language AST.

## Files Included
- `01_system_overview.md` — Module & compile-time dependency DAG + REPL-to-Prover pipeline.
- `02_repl_and_app_state.md` — `Application`, `CommandHistory`, `ProofLog`, `EnvironmentStack`, `ICommand` hierarchy, REPL state & sequence diagrams.
- `03_languages_and_parsing.md` — UTF-8/Symbol tokenizer, Pre-defined CFG (`P, T, V, F, PF`), 9 Placeholder types, `AycockHorspoolEarleyParser` (priority + longest-left-operand tie-breaker), sparse `nonVarTermPositions`, and `Node` (`InternalNode` / `Skolem` / `LeafNode` / `SkolemFunction`) AST.
- `04_environment_and_stack.md` — `EnvironmentStack` (vector-backed, non-empty, root owns predefined rules, non-root has 1 `targetFormula`, pop-on-proven), `SymbolRegistry`, `FormulaAndDefStore`, `GrammarRegistry`, and access segregation (`IEnvironmentReader` / `IActiveEnvironmentWriter`).
- `05_definition_expander.md` — `DefinitionExpander`, `ExpansionMatch`, multi-occurrence selection, automatic parenthesization, `IVariableNameProvider`, and `ICaptureChecker`.
- `06_ast_operations.md` — `INodeVisitor` services (`TreePrinter` + `IColorFormatter`, `TreeMetrics`, `VariableAnalyzer`, `Substitutor`, `AstComparator`, `SubstitutionMatcher`, `PropositionalAbstractor`, `TruthTableChecker`, `GentzenSequentChecker`).
- `07_prover_deductive_and_zfc.md` — `DeductiveSystem` (`E1`–`E3`, `Q1`–`Q2`, `QR1`–`QR2`, `PC1`–`PC2`) and `ZfcAxiomSystem` (9 ZFC axioms/schemas).
- `08_resolution_and_paramodulation.md` — Prenex CNF pipeline, Skolemization, MGU unification, `ResolutionProver`, `ResolutionRefutationProver`, `ParamodulationProver`, and `ProofBudget` (`maxSteps`, `timeout`).

## Key Design Decisions & Invariants (v1)
1. **Execution Model:** REPL with ~30 commands (Create, Modify, Delete, Utility), `CommandHistory`, `ProofLog`, and `EnvironmentStack` (`vector<Environment>`).
2. **Input Splitting:** Contiguous `[a-zA-Z0-9_]+` kept together; whitespace/tabs discarded; every other ASCII symbol and every multi-byte UTF-8 character emitted as an individual token.
3. **Command Matching:** `Simple` (fixed words), `Name` (variable length, `"..."` if >1 word, single-word `nickname`), `Definition` (unquoted, max 1 per syntax).
4. **Dual-Mode Lexer:** `Name` mode registers new terminals + priority-0 rule; `Definition` mode throws `"undefined primitive"` on unknown words.
5. **Duplicates & Nicknames:** Duplicate `Name` syntaxes are allowed iff they have distinct priorities (prompted immediately via `IPriorityPromptProvider`); `nickname`s must be strictly unique.
6. **Global IDs & Safety:** Monotonic `RuleId` and `SymbolId` counters on `EnvironmentStack`; `Node`s only reference IDs in the same or lower frame; active-frame delete/modify is blocked if depended on by another active-frame object.
7. **Precomputed Variables:** Each term/formula stores 4 `Set<SymbolId>`s (`explicitFree`, `explicitBound`, `implicitFree`, `implicitBound`). `Substitutor` fails on implicit variables; `E2`/`E3`/`Q1`/`Q2` check both explicit and implicit occurrences recursively without allocating new ASTs.
8. **Future-Proofing (SOLID/DIP):** UI-dependent prompts (`IVariableNameProvider`, `IPriorityPromptProvider`) and formatting (`IColorFormatter`) are abstracted behind interfaces so the core C++ engine works identically for CLI and a future Website.
