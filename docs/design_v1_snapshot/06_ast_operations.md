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
    }

    class TreePrinter {
        -IColorFormatter formatter
        +printPreorder(Node, IEnvironmentReader) String
    }

    class IColorFormatter {
        <<interface>>
        +formatToken(String token, int bracketDepth) String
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
        +substitute(Node root, SymbolId targetVar, Node replacementTerm, IEnvironmentReader env) Result~Node~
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
    INodeVisitor <|.. TreeMetrics
    INodeVisitor <|.. VariableAnalyzer
    INodeVisitor <|.. Substitutor
    IPropTautologyChecker <|.. TruthTableChecker
    IPropTautologyChecker <|.. GentzenSequentChecker
```

### Notes on Read-Only Unwrapping & Recursive Matching (`E2`/`E3`/`Q1`/`Q2`)
- **Non-mutating parenthesis unwrapping:** `AstComparator` and axiom matchers may unwrap `T -> ( T )`, `F -> ( F )`, `PF -> ( PF )` as a **read-only view** without mutating the original AST or altering operator precedence.
- **Zero-allocation `SubstitutionMatcher` (explicit + implicit):**
  1. Walk `orig` and `target` in parallel preorder (respecting bound variable scoping for `∀`, `∃`, `ε`, `ι`).
  2. At a `LeafNode` variable: if it is a target variable $x_i$, verify `target` matches $y_i$ (or inferred term $t$ in `Q1`/`Q2` without capture); otherwise verify exact `SymbolId` match.
  3. At a `LeafNode` representing a user-defined term/formula `D`:
     - If `target` is the **same** symbol `D`: verify via `D`'s precomputed `VariableSummary` that no substituted $x_i$ (with $x_i \ne y_i$) is free (explicitly or implicitly) in `D`.
     - If `target` is **different**: recursively match `D`'s definition AST against `target`.
    TreePrinter --> IColorFormatter : delegates bracket-depth coloring
    IColorFormatter <|.. AnsiColorFormatter
    IColorFormatter <|.. HtmlColorFormatter
    VariableAnalyzer ..> VariableSummary : computes
    Substitutor ..> VariableSummary : rejects implicit vars & checks capture
```

---

## 2. How Precomputed Variable Sets Work (No Redundant Recursion)

When a new Term or Formula is created in `Environment`:
1. `VariableAnalyzer` performs **one** preorder traversal of its `Node` tree:
   - **Direct `LeafNode(Variable)`:** Added to `explicitFree` (if not currently bound by an enclosing `∀`, `∃`, `ε`, or `ι` binder) or `explicitBound` (if bound). Nested binders are tracked via a local binder-depth map.
   - **Referenced Term/Formula in a `LeafNode` or `InternalNode`:** Its *already precomputed* `explicit` + `implicit` sets are looked up from `IEnvironmentReader` in $O(1)$ and unioned into the new object's `implicitFree` / `implicitBound` sets.
2. The resulting `VariableSummary` (4 non-mutually-exclusive `Set<SymbolId>`s) is stored alongside the Term/Formula in `FormulaAndDefStore`.

---

## 3. Substitution Rules (`Substitutor`)
- **Implicit variable rejection:** If `targetVar` is in `implicitFree` (and not `explicitFree`)—or if `targetVar` only appears implicitly inside a defined symbol—`Substitutor` **fails** (the caller must expand the definition first if they wish to substitute inside it).
- **Bound variable respect:** Substitution does not replace bound occurrences of `targetVar` under `∀`, `∃`, `ε`, `ι`.
- **Capture check:** Uses `VariableSummary` (both explicit and implicit free vars) to ensure no free variable of `replacementTerm` becomes captured by a binder in `root`.
