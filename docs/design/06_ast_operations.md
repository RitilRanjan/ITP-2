# 06. AST Operations, Pretty-Printing & Variable Analysis LLD

This document models operations over the unified `Node` tree (`InternalNode` / `LeafNode`). To preserve **Single Responsibility (SRP)** and **Open/Closed (OCP)**, `Node` remains a lightweight data structure and all operations live in dedicated services/visitors.

## 1. Class Diagram: AST Services & Color Abstraction (DIP)

```mermaid
classDiagram
    class Node {
        <<abstract>>
        -RuleId ruleId
        +accept(INodeVisitor)
    }

    class INodeVisitor {
        <<interface>>
        +visitInternal(InternalNode)
        +visitLeaf(LeafNode)
        +visitSkolemFunction(SkolemFunction)
    }

    class TreePrinter {
        -IColorFormatter formatter
        +printPreorder(Node, IEnvironmentReader) String
    }

    class TreeVisualizer {
        -IColorFormatter formatter
        +renderTree2D(Node, IEnvironmentReader) String
        -computeWidthsAndHeights(Node) LayoutMetrics
    }

    class IColorFormatter {
        <<interface>>
        +formatToken(String token, int depthOrHeight) String
        +formatSemantic(String text, SemanticColor color) String
    }

    class StatePrinter {
        -IColorFormatter formatter
        -TreePrinter treePrinter
        +renderEnvironmentStack(EnvironmentStack stack) String
    }

    class AnsiColorFormatter {
        <<CLI>>
        +formatToken(String token, int bracketDepth) String
    }

    class HtmlColorFormatter {
        <<future Web UI>>
        +formatToken(String token, int bracketDepth) String
    }

    class TreeMetrics {
        +subtreeSize(Node) int
        +depth(Node) int
    }

    class VariableAnalyzer {
        +analyze(Node, IEnvironmentReader) VariableSummary
    }

    class VariableSummary {
        +Set~SymbolId~ explicitFree
        +Set~SymbolId~ explicitBound
        +Set~SymbolId~ implicitFree
        +Set~SymbolId~ implicitBound
    }

    class Substitutor {
        +substituteFreeVarWithTerm(Node* root, SymbolId targetVar, Node* replacementTerm, IEnvironmentReader env) SubstResult
        +substituteVarAll(Node* root, SymbolId oldVar, SymbolId newVar, IEnvironmentReader env) SubstResult
        +substituteVarFree(Node* root, SymbolId oldVar, SymbolId newVar, IEnvironmentReader env) SubstResult
        +substituteVarBound(Node* root, SymbolId oldVar, SymbolId newVar, IEnvironmentReader env) SubstResult
        +instantiatePlaceholders(Node*& macroAst, PlaceholderBindings bindings) void
        +abstractToPlaceholders(Node* lowLevelAst, ReverseBindings bindings) Node*
    }

    class SubstResult {
        +Node* newAst
        +bool satisfiabilityMayChange
    }

    class AstComparator {
        +equals(Node a, Node b, bool unwrapParens) bool
    }

    class SubstitutionMatcher {
        +matchesSimultaneousVarSubst(Node orig, Node target, List~VarPair~ pairs, IEnvironmentReader env) bool
        +findTermSubstitution(Node templateNode, Node instanceNode, SymbolId varId, IEnvironmentReader env) Optional~Node~
    }

    class PropositionalAbstractor {
        +toPropositionalForm(Node folFormula, IEnvironmentReader env) Node
    }

    class IPropTautologyChecker {
        <<interface>>
        +isTautology(Node propFormula) bool
    }

    class TruthTableChecker
    class GentzenSequentChecker

    INodeVisitor <|.. TreePrinter
    INodeVisitor <|.. TreeVisualizer
    INodeVisitor <|.. TreeMetrics
    INodeVisitor <|.. VariableAnalyzer
    INodeVisitor <|.. Substitutor
    TreePrinter --> IColorFormatter : delegates bracket-depth coloring
    TreeVisualizer --> IColorFormatter : delegates height-from-leaf coloring
    StatePrinter --> IColorFormatter : delegates semantic coloring
    StatePrinter --> TreePrinter : formats name & def
    IColorFormatter <|.. AnsiColorFormatter
    IColorFormatter <|.. HtmlColorFormatter
    VariableAnalyzer ..> VariableSummary : computes
    Substitutor ..> VariableSummary : rejects implicit vars & checks capture
    IPropTautologyChecker <|.. TruthTableChecker
    IPropTautologyChecker <|.. GentzenSequentChecker
```

### Notes on 3-Mode Variable Substitution (`oldVar` $\to$ `newVar`) & Capture Detection
1. **Implicit Variable Guard:** If `oldVar` appears in `implicitFree ∪ implicitBound` of `root`, immediately throw an error (user must expand definitions first).
2. **All Ways Substitution Can Change Satisfiability (`satisfiabilityChanged = true`):**
   - **Free-to-Bound Capture (Explicit):** Free `oldVar` lies inside an enclosing `∀ newVar`, `∃ newVar`, `ε newVar`, or `ι newVar`.
   - **Free-to-Bound Capture (Implicit):** `oldVar` is passed into a macro whose `implicitBound` contains `newVar`.
   - **Free-Variable Merge:** Free `oldVar` is replaced by `newVar` when `newVar` already appears in `explicitFree ∪ implicitFree` (e.g., `x ≠ y` becomes `y ≠ y`).
   - **Bound-to-Free Capture (Explicit & Implicit):** Renaming binder `Q oldVar` to `Q newVar` when `newVar` already occurs free (explicitly or implicitly) inside the binder's body.
   - **Inner-Binder Shadowing (Explicit & Implicit):** Renaming outer `Q oldVar` to `Q newVar` when `oldVar` occurs inside an inner `Q' newVar` (or inside a macro with `newVar ∈ implicitBound`).
3. **Single-Pass Algorithm:** Walks `root` in preorder maintaining active binder counts (`oldVar` scope & `newVar` scope) and checking `VariableSummary` (`implicitFree`, `implicitBound`) on macros—returning `true` if any of the 5 conditions triggers, `false` otherwise.

---

### Notes on 2D Tree Rendering & Round-Trip Recoverability
- **Generic 2D Tree Layout (`TreeVisualizer`):**
  1. **Bottom-up pass:** Computes each node's `heightFromLeaf` ($0$ for all leaves, $1 + \max(\text{child heights})$ for internal nodes) and `subtreeWidth` ($\max(\text{labelLen}, \sum \text{childWidth} + \text{gap})$) to handle arbitrary arity and arbitrary label lengths without overlap.
  2. **Top-down rendering:** Centers each parent over its children's span with box-drawing connectors (`┌─┴─┐`) and colors each node via `IColorFormatter` keyed by `heightFromLeaf` (so all leaves share the same color).
- **Round-Trip Recoverability Invariant:** Stored ASTs **always preserve** their parenthesis nodes `( T )`, `( F )`, `( PF )` so pretty-printing and re-parsing round-trip to the exact same AST without misleading the user on associativity or precedence. Only `AstComparator` and axiom matchers unwrap parentheses as a **read-only view** without mutating the original AST or altering operator precedence.
- **Zero-allocation `SubstitutionMatcher` (explicit + implicit):**
  1. Walk `orig` and `target` in parallel preorder (respecting bound variable scoping for `∀`, `∃`, `ε`, `ι`).
  2. At a `LeafNode` variable: if it is a target variable $x_i$, verify `target` matches $y_i$ (or inferred term $t$ in `Q1`/`Q2` without capture); otherwise verify exact `SymbolId` match.
  3. At a `LeafNode` representing a user-defined term/formula `D`:
     - If `target` is the **same** symbol `D`: verify via `D`'s precomputed `VariableSummary` that no substituted $x_i$ (with $x_i \ne y_i$) is free (explicitly or implicitly) in `D`.
     - If `target` is **different**: recursively match `D`'s definition AST against `target`.

---

## 2. How Precomputed Variable Sets Work (No Redundant Recursion)

When a new Term or Formula is created in `Environment`:
1. `VariableAnalyzer` performs **one** preorder traversal of its `Node` tree:
   - **Direct `LeafNode(Variable)`:** Added to `explicitFree` (if not currently bound by an enclosing `∀`, `∃`, `ε`, or `ι` binder) or `explicitBound` (if bound). Nested binders are tracked via a local binder-depth map.
   - **Referenced Term/Formula in a `LeafNode` or `InternalNode`:** Its *already precomputed* `explicit` + `implicit` sets are looked up from `IEnvironmentReader` in $O(1)$ and unioned into the new object's `implicitFree` / `implicitBound` sets (skipping self-references if the macro is recursive, since its own AST is already being traversed).
2. The resulting `VariableSummary` (4 non-mutually-exclusive `Set<SymbolId>`s) is stored in `GlobalSymbolTable::precomputedVars` keyed by `SymbolId`.

---

## 3. Substitution Rules (`Substitutor`)
- **Implicit variable rejection:** If `targetVar` is in `implicitFree` (and not `explicitFree`)—or if `targetVar` only appears implicitly inside a defined symbol—`Substitutor` **fails** (the caller must expand the definition first if they wish to substitute inside it).
- **Bound variable respect:** Substitution does not replace bound occurrences of `targetVar` under `∀`, `∃`, `ε`, `ι`.
- **Capture check:** Uses `VariableSummary` (both explicit and implicit free vars) to ensure no free variable of `replacementTerm` becomes captured by a binder in `root`.

---

## 4. Actual C++ Codebase Mapping: `AST.*` & `PropAbstraction.*`

### Propositional Abstraction, Sequent Calculus & CNF Pipeline (`src/PropAbstraction.h`, `src/PropAbstraction.cpp`)

```mermaid
flowchart LR
    FOL["1st-Order AST (F)"] --> Abs["to_propositional_form(fol) -> prop_abstraction (RAII)"]
    Abs -->|"unique atomic & quantified -> __pv_k"| PF["Propositional AST (PF)"]
    PF --> TT["is_tautology_truth_table (<= 24 Pv, 64-bit mask)"]
    PF --> LK["is_tautology_sequent (Invertible Gentzen LK)"]
    PF --> PCNF["prop_to_cnf_sequent (Conjoins non-axiom LK leaves)"]
    PCNF --> Undo["undo_pf_to_f_rec (fol_to_cnf_sequent / fol_to_cnf_clauses)"]
```

### Recovery & Implementation Invariants
1. **Free-Function API over `node` (`src/AST.h`, `src/AST.cpp`):** `node` (`size_t origin_placeholder = -1`, `Internal{rule_id, children}`, `leaf{symbol_id, space}`) stays pure data; globals `ast_table`, `rule_to_symbol`, `symbol_to_rule`, `raw_macro_defs`, `var_table` store macro ASTs, raw `cR` definitions, and precomputed `var_summary` structs. `ast_equals`, `operator==`, and `operator<` **ignore** `origin_placeholder`, while `copy_ast`, `copy_with_space_from`, `substitute_term_for_var`, `change_*_var`, and `replace_nth_occurrence` preserve `origin_placeholder`.
2. **RAII Temp Symbol Cleanup (`struct prop_abstraction`):**
   - Records `saved_symbol_size` and `saved_rule_size`, allocates temporary `stype::Pv` symbols (`__pv_0`, `__pv_1`, ...) with `PF -> __pv_k` rules, and maps distinct atomic relations / quantified subformulas (compared modulo `unwrap_parens` via `ast_equals(..., true)`) to `pv_to_fol`.
   - `~prop_abstraction()` calls `release_temps()` to pop temp rules/symbols iff they remain at the tail of `rule_table` / `symbol_table` (move-only ownership).
3. **Gentzen `LK` Solver & CNF Clauses:**
   - Converts `PF` ASTs into internal `PropExpr` (`PropOp::{True, False, Var, Not, And, Or, Imp, Iff}`) and `Sequent{gamma, delta}`.
   - `strip_identities` removes `True` from `gamma` and `False` from `delta`; `is_axiom_sequent` closes branches with `False` in `gamma`, `True` in `delta`, or shared `Var`. Non-branching rules (`¬`, `∧` left; `¬`, `∨`, `⇒` right) execute before branching rules.
   - Open leaves produce disjunctive `PF` clauses (`⊥` if empty; `"⊤"` returned if zero open leaves). `prop_to_cnf_sequent` parenthesizes multi-literal `∨` clauses inside `∧`, and `undo_pf_to_f_rec` parenthesizes restored `∀`/`∃` subformulas inside `¬`/`∧`/`∨` so CNF outputs round-trip cleanly through Earley parsing.
