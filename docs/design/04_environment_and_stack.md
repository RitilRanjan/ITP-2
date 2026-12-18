# 04. Environment, Global Symbol/Grammar Tables & EnvironmentStack LLD

This document models the high-performance, stack-indexed `EnvironmentStack` backed by two global tables (`GlobalSymbolTable` and `GlobalGrammarTable`) with $O(1)$ symbol lookup, $O(\log n)$ CFG range queries, and $O(1)$-per-item rollback when popping environments.

## 1. Class Diagram: Stack-Indexed Global Tables & Segregated Interfaces (ISP + DIP)

```mermaid
classDiagram
    class IEnvironmentReader {
        <<interface>>
        +lookupSymbol(String nickname) Optional~SymbolId~
        +getSymbol(SymbolId) SymbolEntry
        +isFormulaProven(SymbolId) bool
        +getTargetFormulaId() Optional~SymbolId~
    }

    class IGrammarReader {
        <<interface>>
        +getRule(RuleId) ProductionRule
        +findRulesByLhs(SymbolId lhs) IteratorRange
    }

    class EnvironmentStack {
        -Vector~Environment~ frames
        -GlobalSymbolTable symbolTable
        -GlobalGrammarTable grammarTable
        +EnvironmentStack()
        +reader() IEnvironmentReader
        +grammarReader() IGrammarReader
        +activeFrame() Environment
        +pushWithTarget(Node* target)
        +popActive()
    }

    class Environment {
        -bool isRoot
        -Optional~SymbolId~ targetFormulaId
        -Optional~SymbolId~ parentFormulaId
        -uint startSymbolIndex
        -uint startRuleIndex
        -UnorderedSet~SymbolId~ provenFolFormulaIds
        -UnorderedSet~SymbolId~ assumedFreeVars
    }

    class GlobalSymbolTable {
        -Vector~SymbolEntry~ entries
        -UnorderedMap~String, SymbolId~ nicknameToId
        -UnorderedMap~SymbolId, List~String~~ longNames
        -UnorderedMap~SymbolId, Optional~Node*~~ macroDefinitions
        -UnorderedMap~SymbolId, VariableSummary~ precomputedVars
        +insert(SymbolEntry) SymbolId
        +popLastInActive()
        +lookup(String nickname) Optional~SymbolId~
        +get(SymbolId) SymbolEntry
        +rollbackTo(uint startSymbolIndex)
    }

    class SymbolEntry {
        -String nickname
        -SymbolKind kind
        -Optional~RuleId~ definingRuleId
    }

    class GlobalGrammarTable {
        -OrderedMap~ProductionRule, RuleId~ ruleToId
        -Vector~MapIterator~ ruleById
        +insert(ProductionRule) RuleId
        +updatePriority(RuleId, float newPriority)
        +get(RuleId) ProductionRule
        +findRulesByLhs(SymbolId lhs) IteratorRange
        +rollbackTo(uint startRuleIndex)
    }

    class ProductionRule {
        -SymbolId lhs
        -List~SymbolId~ rhs
        -float priority
        +operator<(ProductionRule other) bool
    }

    EnvironmentStack *-- "1..*" Environment : owns (never empty)
    EnvironmentStack *-- GlobalSymbolTable
    EnvironmentStack *-- GlobalGrammarTable
    IEnvironmentReader <|.. EnvironmentStack
    IGrammarReader <|.. GlobalGrammarTable
    GlobalSymbolTable *-- SymbolEntry
    GlobalGrammarTable *-- ProductionRule
```

### Key Design & Performance Properties
1. **Stack-Indexed Rollback:** Each `Environment` stores `startSymbolIndex` and `startRuleIndex`. Popping an `Environment` simply pops `entries` and `ruleById` from the back down to those indices while erasing the corresponding entries from `nicknameToId` and `ruleToId`.
2. **Predefined Non-Terminals (`P, T, U, V, F, PF`):** Placed at `SymbolId` indices `0..5` in `entries` (`SymbolId` = vector index, not stored in `SymbolEntry`), and **excluded** from `nicknameToId` so users can freely name variables `T`, `V`, etc.
3. **LIFO Deletion in Active Frame:** Deletion in the active environment only happens from the back (`pop_back`) of `entries` and `ruleById`, guaranteeing no newer symbol can depend on a deleted symbol.
4. **Safe Priority Update (`updatePriority`):** Because `ProductionRule::operator<` compares `(LHS, RHS, priority)`, changing a rule's priority erases the old map entry via `ruleById[ruleId]`, re-inserts with the new priority, and updates `ruleById[ruleId]` in $O(\log n)$ (never called during parsing).
5. **Proven Formulas & Cascade Pop:** Each `Environment` owns an `UnorderedSet<SymbolId> provenFolFormulaIds` (only 1st-order `Formula` and `FormulaSchema` IDs can be proven). When `targetFormulaId` is proven, the frame pops, marks `parentFormulaId` proven in the new top frame, and cascades if that frame's target is now also proven.
6. **Natural vs. Assumed Variables (`intro` Soundness):** Variables are created as `NaturalVariable` (or `AssumedVariable` when introduced by `∃`-`intro` in the active frame). A variable's kind is never mutated from `NaturalVariable` to `AssumedVariable`, so popping a child frame never requires reverting variable kinds. Local assumptions (`imply`/`contra`) record free vars in `assumedFreeVars`.
7. **In-Place Modification Guard (`intro` / `neg+` / `neg-`):** Modifying a formula `f1` in-place replaces its `macroDefinitions[f1]` AST (never sharing raw `Node*` pointers with other formulas, avoiding dangling references) and is permitted only if `f1` was created in the active frame and has zero dependents in `entries` created after `f1` (for `intro`), updating `precomputedVars[f1]`.
8. **Benchmark Side Note (`vector<string>` vs. `deque<string_view>`):** Primary design uses `std::vector<SymbolEntry>` + `std::unordered_map<std::string, SymbolId>` for contiguous cache-friendly indexing. Alternative to benchmark after completion: `std::deque<SymbolEntry>` + `std::unordered_map<std::string_view, SymbolId>` (eliminates 2× string storage without invalidating `string_view`s on `push_back`).

---

## 2. State Diagram: Non-Root Environment Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Active : Pushed onto EnvironmentStack<br/>(records startSymbolIndex & startRuleIndex)
    Active --> Suspended : Child Environment pushed on top<br/>(becomes Read-Only)
    Suspended --> Active : Child Environment popped
    Active --> TargetProven : Target Formula added to provenFolFormulaIds
    TargetProven --> [*] : Destroyed & Popped<br/>(rolls back GlobalSymbolTable & GlobalGrammarTable)
```

---

## 3. Sequence Diagram: Updating a Production Rule's Priority

```mermaid
sequenceDiagram
    actor User
    participant Cmd as ModifyPriorityCommand
    participant Gram as GlobalGrammarTable
    participant Map as ruleToId (std::map)
    participant Vec as ruleById (vector)

    User->>Cmd: Change priority of ruleId to newP
    Cmd->>Gram: updatePriority(ruleId, newP)
    Gram->>Vec: oldIter = ruleById[ruleId] (O(1))
    Gram->>Map: Check (oldIter->lhs, oldIter->rhs, newP) not already present
    Gram->>Map: erase(oldIter)
    Gram->>Map: newIter = insert({lhs, rhs, newP}, ruleId) (O(log n))
    Gram->>Vec: ruleById[ruleId] = newIter (O(1))
    Gram-->>Cmd: Success (no dangling iterators)
```

---

## 4. Actual C++ Codebase Mapping (`src/Environment.h`, `src/Environment.cpp`, `src/lexer.h`)

To make the C++ implementation directly recoverable from this LLD:
- **`struct environment` (`src/Environment.h`):**
  - `size_t symbol_start`, `size_t rule_start`, `size_t target`, `size_t parent_prove`, `u_ss_t proven`, `u_ss_t assumed_vars` (free variables fixed by local assumptions such as `imply`/`contra` so `rule_QR` rejects generalizing them).
- **Predefined Grammar (`precompute(FormalTheory theory = FormalTheory::ZFC)` in `src/Environment.cpp`):**
  - Registers `enum class FormalTheory{ FOL = 0, ZFC = 1, PA = 2 }` and `FormalTheory current_theory`.
  - Registers all 6 predefined non-terminals (`P`, `T`, `U`, `V`, `F`, `PF`) in `pre_defined_map` (NOT in `symbol_map`, so users can freely use names like `P` or `F` as variable nicknames).
  - **Base (`FOL`):** Registers `( ) ε ι ¬ ∧ ∨ ⇒ ⇔ ∀ ∃ ⊥ ⊤ =` and rules for `P -> T | F | PF`, `T`, `F` (with `T = T`), and `PF`.
  - **`ZFC`:** Adds terminal `∈` and production `F -> T ∈ T`.
  - **`PA`:** Adds constant `0` (`stype::c`), terminal `S` (`stype::ot`), and productions `T -> 0 | S T`.
  - **`symbol_to_rule`, `rule_slot_placeholders`, `cr_patterns`, `raw_macro_defs`:** Global tables indexing each macro's defining `rule_id`, per-slot original placeholders for `Name` and `cR` rules, `cR` pattern `(space, symbol_id)` sequences, and unparsed raw definitions for macros using `cR` in `Definition`. When a macro's nickname matches a newly created token in its `signature` (e.g. `one` or `pred` in `pred(u1)`), `register_macro` reuses that token's `symbol_id` and upgrades its `stype` so `symbol_map` and the production rule share the exact same ID.
  - **`stype` 8 concrete macro/term/formula/schema variants (`src/lexer.h`):** `fm` (FunctionMacro), `tm` (Term), `fs` (FunctionSchema), `ts` (TermSchema), `rm` (RelationMacro), `fo` (Formula), `rs` (RelationSchema), and `fos` (FormulaSchema), assigned automatically by `register_macro` (and `resolve_prompt_input`), providing $O(1)$ helpers `is_function_like`, `is_relation_like`, `is_schema_type`, `is_term_or_term_schema`, `is_formula_or_formula_schema`, and `is_provable_formula_symbol`.

## 5. Reference-Counted Deletion (`do`) & Table Compaction (`reorganise`) — Implemented
- **Tombstone Slot Preservation:** Deleting an object `x` removes it from `symbol_map` / `rule_map` and marks `symbol_table[x].name = ""` and `rule_table[rid] = rule_map.end()` **without** shifting indices or reusing middle slots. This preserves monotonic `[symbol_start, next.symbol_start)` environment slicing, `CmdTxGuard`, `TempRepBindingsGuard`, and `SavedSlice` tail capture (table scanners simply skip tombstones).
- **Dependency Tracking (`compute_dependency_info()`):**
  - `raw_macro_defs` stores pre-lexed `(space, symbol_id)` token sequences (`vector<pair<size_t, size_t>>`) rather than raw strings so symbol IDs are known immediately before expansion (`format_lexed_tokens` renders them back to text).
  - Tracks per-rule reference counts (`rule_dep[rid]` = AST nodes using `rid`) and per-symbol dependency counts (`sym_dep[sid]` = AST leaves + `raw_macro_defs` token refs + `cr_patterns` + `rule_slot_placeholders`, excluding self-references inside `x`'s own definition/`cR` rules) plus owned rule sets (`symbol_to_rule[x]`, `cR` epsilon + recursive rules, and RHS rules).
  - `do <x>` fails if `total_dep(x) > 0` (reporting both `object dependency count` and `production rule dependency count`), or if `x` is a predefined primitive (`< env_stack[0].symbol_start`), an `assumed_vars` variable, or any active mission's `target` / `parent_prove`. On success, `x`, its owned rules, and any orphaned user `stype::ot` signature tokens are tombstoned, `x` is erased from `proven` across all frames, and a `RecycleKind::DeletedObject` record is pushed to `PermanentRecycleBin` for full `undo`/`redo`.
- **Brute-Force Compaction (`compact_tables_reorganise` / `reorganise`):** Compaction command that scans live entries in `symbol_table` and `rule_table`, removes all tombstone gaps by shifting subsequent entries backward, rebuilds `rule_map`/`symbol_map`/`rule_table`/auxiliary maps (`ast_table`, `raw_macro_defs`, `cr_patterns`, `long_names`, `var_table`, `symbol_to_rule`, `rule_to_symbol`, `rule_slot_placeholders`), remaps all `symbol_id`/`rule_id`/`symbol_start`/`rule_start`/`proven`/`target`/`parent_prove`/`assumed_vars` indices across live structures and `environment` frames, and clears both recycle bins, deletes any swap file on disk, and resets `undo_history` (`cursor = 0`) so `undo` refuses going beyond `reorganise`.
