# 09. REPL Commands, Command Registry & Persistence LLD

This document catalogs all **53 REPL commands**, their `SyntaxPattern` disambiguation rules, their interaction with `EnvironmentStack` / Prover / AST modules, and the state/history persistence layer.

## 1. Class Diagram: Command Registry & Persistence (OCP + DIP)

```mermaid
classDiagram
    class CommandRegistry {
        -Map~String, ICommandHandler~ handlers
        +register(ICommandHandler)
        +dispatch(List~String~ tokens, AppContext ctx) CommandResult
        +getHelpEntries() List~CommandHelp~
    }

    class ICommandHandler {
        <<interface>>
        +name() String
        +syntaxes() List~SyntaxPattern~
        +isUndoable() bool
        +execute(MatchedArgs args, AppContext ctx) CommandResult
    }

    class AppContext {
        +EnvironmentStack envStack
        +CommandHistory history
        +PermanentRecycleBin permBin
        +TempRecycleBin tempBin
        +ProofLog proofLog
        +IUserPromptService prompts
        +IStatePersistence statePersistence
        +IHistoryPersistence historyPersistence
    }

    class IUserPromptService {
        <<interface>>
        +requestPriority(duplicateName, usedPriorities) float
        +requestPlaceholderNickname(placeholderId, expectedKind) SymbolId
        +requestConfirmation(message) bool
        +requestFileName(prompt) String
    }

    class IStatePersistence {
        <<interface>>
        +listSavedStates() List~FileMetadata~
        +saveState(String fileName, AppContext ctx) Result
        +loadState(String fileName, AppContext ctx) Result
    }

    class IHistoryPersistence {
        <<interface>>
        +listHistoryFiles() List~FileMetadata~
        +saveHistory(String fileName, List~String~ commands) Result
        +loadHistoryCommands(String fileName) List~String~
    }

    CommandRegistry *-- ICommandHandler
    ICommandHandler ..> AppContext : executes against
    AppContext --> IUserPromptService : DIP (CLI / Web)
    AppContext --> IStatePersistence : save / show / load
    AppContext --> IHistoryPersistence : save_h / show_h / load_h
```

---

## 2. Complete Catalog of Commands

### A. Primitive & Placeholder Creation (1–7)
| # | Syntax | Behavior |
|---|---|---|
| 1 | `cv v1 v2 ... vn` | Create $n \ge 1$ 1st-order variables in active env (errors if any name already exists in `nicknameToId`). |
| 2–5 | `cpv`, `cpt`, `cpu`, `cpf` `x1 ... xn` | Create $n \ge 1$ standard placeholders (Var, Term, NonVarTerm, Formula) + `V->x`, `T->x`, `U->x`, `F->x` rules. |
| 6 | `cdv`, `cdt`, `cdu`, `cdf` `x1 ... xn` | Create $n \ge 1$ distinct-per-repetition placeholders + rules. |
| 7 | `cR r <pattern>` | Create `RepetitionPlaceholder` `r` with `r -> ε` and left-recursive `r -> r <pattern>`. |

### B. Macros, Terms, Formulas & Schemas (8–9)
| # | Syntax | Behavior |
|---|---|---|
| 8 | `def_f f ["signature"] [def]` | Create Function Macro/Term/FunctionSchema/TermSchema nicknamed `f`. No `"..."` $\implies$ short (`name = f`). Empty `def` $\implies$ schema. Lexes `signature` (new terminals + `U -> semiReduced` rule), then lexes/parses `def`. |
| 9 | `def_r r ["signature"] [def]` | Same as `def_f` for Relation Macro/Formula/RelationSchema/FormulaSchema (`F -> semiReduced` rule). |

### C. Axiom, Inference, Epsilon, Iota & Lean-Style Apply (10–14)
| # | Syntax | Behavior |
|---|---|---|
| 10 | `ua f1 A` | Attempt to prove mandatory formula `f1` using axiom `A ∈ {E1, E2, E3, Q1, Q2, extension, regularity, specification, pairing, union, power, infinity, replacement, choice}`. Adds `f1` to active `provenFolFormulaIds` on success. |
| 11 | `ir g1 A f1 ... fn` | Attempt to prove mandatory `g1` via `A ∈ {QR1, QR2, PC, PC2}` using proven premises `f1..fn` ($n \ge 0$). (`QR1`: `Φ ⇒ Ψ(y) ⊢ Φ ⇒ ∀x Ψ(x)`; `QR2`: `Ψ(y) ⇒ Φ ⊢ ∃x Ψ(x) ⇒ Φ`, both requiring `y ∈ NaturalVariable`, `y ∉ assumedFreeVars`, `y ∉ free(Φ)`.) |
| 12 | `apply A [f1 ... fn]` / `apply search [t] [s]` | Lean-style target proof command: applies an axiom `A` (no premises), an inference rule `A` (`f1..fn`), or bounded dovetailing graph search (`search [time_sec] [space_limit]`) directly to `activeEnv.targetFormulaId` (disallowed in root env). |
| 12a | `apply2 <QR1\|QR2> <new_target> [fresh_var]` | Backward quantifier reduction on an implication target inside a mission (`Φ ⇒ ∀x Ψ(x)` $\to$ `Φ ⇒ Ψ(y)` for `QR1`; `(∃x Ψ(x)) ⇒ Φ` $\to$ `Ψ(y) ⇒ Φ` for `QR2`). Rejects if `QR1`/`QR2` is locked or `y` violates side conditions. |
| 12b | `apply3 <proven_imp> <new_target>` | Backward Modus Ponens inside a mission: given proven `Ψ ⇒ Φ` matching active target `Φ`, sets active target to `<new_target> := Ψ`. |
| 13 | `epsilon f1 t1 f2` | Verify `f1` is proven of form `∃x f(x)` (`x` is a variable). Create term `t1 := ε x f(x)` and proven formula `f2 := f(t1)`. |
| 14 | `iota f1 t1 f2 v1 f3` | Verify `f1` is proven of form `∃x (f(x) ∧ ∀y (f(y) ⇒ x=y))` and `v1` not free in `f1`. Create term `t1 := ι x f(x)`, proven `f2 := f(t1)`, and proven `f3 := ∀v1 (f(v1) ⇔ v1=t1)`. |

### D. Expansion, Substitution, Rewriting & Normal Forms (15–22)
| # | Syntax | Behavior |
|---|---|---|
| 15 | `fold t1/f1 [n] t2/f2 t3/f3` / `fold t1/f1 [n] [f3]` | **Expr mode:** Expand $n$-th (or all) occurrence of `t1`/`f1` inside `t2`/`f2`, saving as `t3`/`f3`. **Target mode:** Expand inside `activeEnv.targetFormulaId` (replacing target with `f3`, or in-place if `f3` omitted and target was created in active env). |
| 16 | `is t1/f1 [n] t2/f2 t3/f3 t4/f4` | Instantiate $n$-th (or all if `n` omitted) occurrence of schema `t2`/`f2` inside `t1`/`f1` with concrete object `t3`/`f3` (verified by `areNamesSimilar` + capture check), saving as `t4`/`f4` (proven if `f1` was proven and no capture). |
| 17 | `st v1 t1 [n] t2/f2 t3/f3` | Substitute $n$-th (or all) free occurrence of `v1` with `t1` in `t2`/`f2` $\to$ `t3`/`f3`. Throws if `v1` is implicitly free. Propagates proven if no variable capture. |
| 18 | `cb v1 v2 [n] t2/f2 t3/f3` | Substitute $n$-th (or all) bound occurrence of `v1` with `v2`. Throws if implicitly bound. Propagates proven if no capture. |
| 19 | `ca v1 v2 [n] t2/f2 t3/f3` | Substitute $n$-th (or all) free or bound occurrence of `v1` with `v2`. |
| 20–21 | `cnf f1 f2`, `dnf f1 f2` | Convert `f1` to Prenex CNF / Prenex DNF saved as `f2`. Propagates proven status. |
| 22–23 | `simp_l` / `simp_r` `f1 [n] t2/f2 t3/f3` | Using **proven** `f1` (`t4 = t5` or `f4 ⇔ f5`), replace $n$-th (or all) occurrence of LHS with RHS (`simp_l`) or RHS with LHS (`simp_r`), checking no capture and no `assumedFreeVars` violation before propagating proven status. |

### E. Automated Provers (24–26)
| # | Syntax | Behavior |
|---|---|---|
| 24–25 | `rr f1 [t]`, `rrp f1 [t]` | Run Resolution Refutation (`rr`) or Paramodulation (`rrp`) for at most `t` seconds (unlimited if omitted). Marks `f1` proven in active env on `⊥`. |
| 26 | `auto f1` | Try all axioms $\to$ recursively strip `Φ ⇒ ∀x Ψ` (`x ∉ free(Φ)`) / `∃x Φ ⇒ Ψ` (`x ∉ free(Ψ)`) $\to$ PC2 CNF clause decomposition (stopping if single unchanged clause) and recurse on each clause. |
| 26a | `search <f1> [time_limit_sec] [space_limit]` | Bounded dovetailing forward graph search (`src/GraphSearch.h/.cpp`, defaults `5.0`s, `2500` structures). Interleaves term/formula generation by depth with immediate axiom/`PC`/`PC2` checks and MP/conjunction/biconditional/double-negation/syllogism/`Q1`/`QR1`/`QR2` closure while respecting game-mode axiom/rule locks and `assumed_vars`. |

### F. Proof Structuring, Missions, Subgoals & Natural-Style Shortcuts (27–39)
| # | Syntax | Behavior |
|---|---|---|
| 27 | `mission f1` | Push new `Environment` with `targetFormulaId = f1` and `parentFormulaId = f1`. |
| 28 | `contra f1 f2 f3` | Push new `Environment` with `parentFormulaId = f1`, `f2 := ¬f1` (proven locally; free vars added to `assumedFreeVars`), and `targetFormulaId = f3 := ⊥`. |
| 29 | `exit` | Pop active env without proving `parentFormulaId` (pushed to `PermanentRecycleBin`); if root env, exit program. |
| 30 | `intro [f1] v1/t1 f2` | 4 modes (no in-place modification): Forward on `f1` (`∀x f3(x)` + `t1` $\to$ `f3(t1)`; `∃x f3(x)` + fresh `v1` $\to$ `f3(v1)` as `AssumedVariable`) OR backward on `targetFormulaId` (`∀x f3(x)` + fresh `v1` $\to$ `f3(v1)`; `∃x f3(x)` + `t1` $\to$ `f3(t1)`). `f2` is mandatory. |
| 31–32 | `neg+ [f1] [f2]`, `neg- [f1] [f2]` | Double-negation intro (`¬¬f1`) / elim (`¬¬f2` $\to$ `f2`). 1-arg disambiguated via `lookup(arg1)` existing vs new. |
| 33–34 | `and f1 f2 f3`, `or f1 f2 f3` | Extract `f2`, `f3` from `f1 = f2 ∧ f3` (both proven if `f1` proven) or `f1 = f2 ∨ f3` (unproven helper formulas). |
| 35 | `split f1 f2` | When `targetFormula = f1 ∧ f2`, update active target to `f1` and push child mission with `target = f2`. |
| 35a | `iff f1 f2` | When `targetFormula = A ⇔ B`, create `f1 := A ⇒ B` (becomes active target) and push child mission `f2 := B ⇒ A` (proved first, then `f1`). |
| 36–37 | `left f1`, `right f2` | When `targetFormula = f1 ∨ f2`, create `f1` (or `f2`) and replace active target with it. |
| 38 | `imply f1 f2` | When `targetFormula = f1 ⇒ f2`, create `f1` (proven locally; free vars added to `assumedFreeVars`) and `f2` (new active target). |
| 39 | `df f1` | Remove `f1` from `provenFolFormulaIds` across all environments (recording state in `PermanentRecycleBin` for `undo`). |

### G. Grammar Priority, Inspection, Persistence & Undo/Redo (40–53)
| # | Syntax | Behavior |
|---|---|---|
| 40 | `priority t1/f1 x` | Update the priority of `t1`/`f1`'s production rule to float `x`. If `(LHS, RHS, x)` clashes with an existing rule, the update succeeds and recursively prompts for a new priority for the clashing rule until no clashes remain. |
| 41 | `print t1/f1` | Render the AST of `t1`/`f1` as a 2D colored tree via `TreeVisualizer`. |
| 41a | `occ <fold\|is\|st\|cb\|ca\|simp_l\|simp_r> ...` | Read-only occurrence inspector highlighting all 1-based matching positions `[1: ...]`, `[2: ...]`, … inline plus a numbered breakdown (matches the exact `n` indices used by transformation commands). |
| 42 | `state` | Render all environments bottom-to-top via `StatePrinter`: stack position in **red**, non-empty object category headings in **orange** (empty omitted), `nickname` in **black**, and `name` + `definition` with bracket-depth color cycling. |
| 43–45 | `save`, `show`, `load` | Persist/list/reload full `AppContext` state snapshots in `program_states/`. `save` auto-calls `show` on filename collision; `save`/`load` request user confirmation. |
| 46–48 | `save_h`, `show_h`, `load_h` | Save/list/replay REPL commands in `history_files/`. `save_h` saves commands since program start or last `load_h` (with confirmation). |
| 49–50 | `undo`, `redo` | Reverse (`cursor--`) or re-apply (`cursor++`) commands using `PermanentRecycleBin` and `TempRecycleBin` with bounds checking. Neither is recorded in `CommandHistory`. |
| 51–52 | `swap x`, `restore x` | Move the bottom `x` records of `PermanentRecycleBin` to secondary storage (`ISwapStorage`), or restore `x` records back to the bottom of `PermanentRecycleBin`. |
| 53 | `help [cmd]` / `guide [cmd]` | Print color-formatted reference (command names, syntax, argument meanings, state changes, and examples) for all registered commands or a single command `cmd`. |
| 54 | `unfold [t1/f1] [n] f2 f3` | *(Planned command; matcher exists in `DefinitionExpander`)* Verify that expanding `t1`/`f1` inside `f2` matches proven `f3` and mark `f2` proven. |
| 55 | `do <x>` | Delete user object `x`, its owned production rule(s), and orphaned `stype::ot` signature tokens iff total dependency count $= 0$ (`x` becomes an empty-name tombstone and its rules become `rule_map.end()`; fails if `total_dep > 0`, reporting both object and rule counts; reversible via `RecycleKind::DeletedObject`). |
| 56 | `reorganise` | Brute-force compaction scanning `symbol_table` and `rule_table`, removing tombstones by shifting subsequent entries left, rebuilding all table/map/AST/environment indices, clearing both recycle bins + swap file on disk, and resetting `undo_history` (`cursor = 0`). |

---

## 3. Lossless Persistence Formats (`save` / `load` & `save_h` / `load_h`)
- **History Files (`history_files/*.zfch` + `<name>.md` companion):** Plain UTF-8 line-delimited text beginning with `# THEORY: <FOL|ZFC|PA>` followed by one REPL command per line (`load_h` rejects histories belonging to a different active formal theory), plus a `<name>.md` Markdown companion rendering macro signatures (`"..."`), definitions, and repetition patterns in LaTeX (`$...$`).
- **Program State Files (`program_states/*.zfcstate` + `<name>.md` companion):** Versioned, length-prefixed, canonical little-endian **compact binary format** (`"ZFC1"` magic + `uint32` version `3` — backward-compatible with `v1`/`v2` — + `uint8` `FormalTheory` tag; `load` enforces theory equality in Creative Mode) plus an automatically emitted `<name>.md` Markdown snapshot rendering theory metadata, live symbol signatures (`long_names`), `cR` patterns, AST definitions, and saved command history in LaTeX (`$...$`):
  1. `GlobalSymbolTable`: `entries` count, each `SymbolEntry` (`nickname`, `SymbolKind`, `definingRuleId`), sparse `longNames`, `precomputedVars`, and `macroDefinitions` (each `Node*` serialized in preorder as `[nodeTag, ruleId, (symbolId | childCount)]`—no raw pointers).
  2. `GlobalGrammarTable`: `ruleById` count, each `ProductionRule` (`lhs`, `rhs`, exact IEEE-754 `float` `priority`).
  3. `EnvironmentStack`: frame count + per-frame `isRoot`, `targetFormulaId`, `parentFormulaId`, `startSymbolIndex`, `startRuleIndex`, `provenFolFormulaIds`, `assumedFreeVars`.
  4. `CommandHistory` + `cursor` + `PermanentRecycleBin` + `TempRecycleBin` + swap file link (`swapFilePath`, `swappedOutCount`).

---

## 4. Current Implementation Status (`src/Commands.h/.cpp`, `src/GraphSearch.h/.cpp`, `src/Persistence.h/.cpp`, `src/RecycleBin.h/.cpp`, `src/GameMode.h/.cpp`, `tests/test_commands.cpp`, `tests/test_persistence.cpp`, `tests/test_gamemode.cpp`, `tests/test_ported_games.cpp`)
- **Implemented Commands:** `cv`, `cpv`, `cpt`, `cpu`, `cpf`, `cdv`, `cdt`, `cdu`, `cdf`, `cR`, `def_f`, `def_r`, `ua`, `ir`, `apply`, `apply2`, `apply3`, `epsilon`, `iota`, `fold`, `is`, `st`, `cb`, `ca`, `cnf`, `dnf`, `auto`, `search`, `simp_l`, `simp_r`, `mission`, `contra`, `exit`, `intro`, `neg+`, `neg-`, `and`, `or`, `split`, `iff`, `left`, `right`, `imply`, `df`, `do`, `priority`, `occ`, `print`, `state`, `save`, `show`, `load`, `save_h`, `show_h`, `load_h`, `undo`, `redo`, `swap`, `restore`, `reorganise`, `hint`, `help`, `guide` (each command emitting immediate ANSI color feedback showing created/modified/expanded ASTs and status).
- **Game Mode Locking, UX & 64-Level Curriculum (`src/GameMode.h/.cpp`, `tests/test_ported_games.cpp`):**
  - `GameLevel` supports `## Theory:` (`FOL`, `ZFC`, `PA`), `## Locked/Allowed Commands|Axioms|Rules`, atomic single-command `'...'` hints (no `Hint x/y:` prefix, quoted command highlighted in red), and ignored `## Walkthrough` reference solutions.
  - Game menu orders `basics_of_itp` (22 levels, `FOL`), `advanced_repl_commands` (19 levels, `FOL`), `natural_number_game` (8 levels, `PA`), `set_theory` (15 levels, `ZFC`), then any additional folders; Creative Mode prompts for `FOL`/`ZFC`/`PA` at startup.
- **Top-Level & Expansion Normalization Invariants:** `save_new_expr_symbol` and `replace_ast_in_place_ctx` reset leading spacing on the leftmost leaf (`set_lead_sp(..., 0)`) when extracting subformulas (`imply`, `and`, `or`, `left`, `right`, `intro`, `neg-`). In `src/DefinitionExpander.cpp`, `expand_match_subtree` strips any outer single-child `P` wrapper from zero-ary `ast_table[macro_id]` definitions so `replace_at_path` (`T -> U`) coalescing and `PC2` atomic equality remain exact.
- **Deferred / Planned Commands & Modules:** `unfold` (command wrapper; matcher exists in `DefinitionExpander`), `rr`, `rrp` (Skolemization/MGU/Resolution engine).
