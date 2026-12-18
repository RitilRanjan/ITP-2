# 08. Automated Proving: Prenex CNF, Skolemization, Resolution & Paramodulation LLD

This document models the automated theorem proving (ATP) module: formula normalization to Prenex CNF, Skolemization, Most General Unifier (MGU), Resolution, Resolution Refutation, and Paramodulation.

## 1. Pipeline: Formula $\to$ Prenex CNF $\to$ Skolemized Clauses

```mermaid
flowchart LR
    Input["1st-Order Formula<br/>(Node)"] --> Imp["1. Eliminate ⇒ and ⇔<br/>(uses copy())"]
    Imp --> NNF["2. Push Negations Inward<br/>(¬∀→∃¬, ¬∃→∀¬, ¬¬R→R)"]
    NNF --> Alpha["3. Alpha Conversion<br/>(Capture-safe bound var rename)"]
    Alpha --> Prenex["4. Pull Quantifiers Outward<br/>& Distribute ∨ over ∧"]
    Prenex --> Skolem["5. Skolemize & Drop Quantifiers<br/>(SkolemFunction + MetaVars)"]
    Skolem --> Clauses["Skolemized Clauses<br/>(Ready for MGU / Resolution)"]
```

---

## 2. Class Diagram: Normalization, Unification & Resolution Engine (SOLID)

```mermaid
classDiagram
    class FormulaNormalizer {
        +eliminateImplications(Node) Node
        +pushNegationsInward(Node) Node
        +alphaConvert(Node, IEnvironmentReader) Node
        +toPrenexCnf(Node, IEnvironmentReader) Node
    }

    class Skolemizer {
        -uint64 nextSkolemId
        +skolemize(Node prenexCnf) Node
    }

    class Unifier {
        -Map~SymbolId, Node*~ bindings
        +bind(SymbolId varId, Node* term)
        +apply(Node* formula) Node
    }

    class MguFinder {
        +findMGU(Node* a, Node* b) Optional~Unifier~
        -occursCheck(SymbolId varId, Node* term) bool
    }

    class ProofBudget {
        +int maxSteps
        +Duration timeout
    }

    class IAutomatedProver {
        <<interface>>
        +prove(List~Node*~ provenFormulas, Node* target, IEnvironmentReader env, ProofBudget budget) ProofResult
    }

    class ResolutionProver {
        -FormulaNormalizer normalizer
        -Skolemizer skolemizer
        -MguFinder mgu
        +prove(List~Node*~ provenFormulas, Node* target, IEnvironmentReader env, ProofBudget budget) ProofResult
    }

    class ResolutionRefutationProver {
        -FormulaNormalizer normalizer
        -Skolemizer skolemizer
        -MguFinder mgu
        +prove(List~Node*~ provenFormulas, Node* target, IEnvironmentReader env, ProofBudget budget) ProofResult
    }

    class ParamodulationProver {
        +prove(List~Node*~ provenFormulas, Node* target, IEnvironmentReader env, ProofBudget budget) ProofResult
    }

    IAutomatedProver <|.. ResolutionProver
    IAutomatedProver <|.. ResolutionRefutationProver
    ResolutionRefutationProver <|-- ParamodulationProver : extends with equality/equiv/imp rewriting
    ResolutionProver --> FormulaNormalizer
    ResolutionProver --> Skolemizer
    ResolutionProver --> MguFinder
    MguFinder ..> Unifier : produces
```

### Design Notes & Invariants
1. **Total Ordering (`operator<`) & `copy()` on `Node`:** `Node::operator<` compares `ruleId` first, then recurses on children (and `symbolId` for `LeafNode`). This enables storing clauses in ordered `Set`s to detect saturation and avoid duplicate resolvents.
2. **Skolemization IDs:** `SkolemFunction` inherits `ruleId` from `Node` (via `Skolem`) and uses it as its auto-generated Skolem function ID—never polluting `SymbolRegistry`.
3. **Paramodulation Rules:** In addition to resolution, `ParamodulationProver` rewrites using:
   - `t1 = t2`: substitutes `t1 ↔ t2` (via MGU on subterms).
   - `R3 ⇔ R4`: substitutes `R3 ↔ R4`.
   - `R1 ⇒ R2`: substitutes `R2` for `R1` (positive polarity) / `R1` for `R2` (refutation/negative polarity).
4. **Termination Guard:** Both resolution and paramodulation should accept a step/depth/timeout budget so the REPL never hangs indefinitely on unprovable or infinite-branching ZFC formulas.
