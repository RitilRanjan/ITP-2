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
        +toPrenexDnf(Node, IEnvironmentReader) Node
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

---

## 3. Implemented Normalization & Automated Proving (`src/NormalForms.h/.cpp`)
- **`to_prenex_cnf` / `to_prenex_dnf`:** Implements steps 1–4 of the normalization pipeline: eliminates $\Rightarrow$/$\Leftrightarrow$, pushes negations inward (`push_neg_in`), alpha-renames colliding bound variables before pulling quantifiers outward (`pull_quantifiers` with fresh variable allocation via `allocate_fresh_nv` and `remap_var_rule_if_needed` in `src/AST.cpp`), converts the matrix via Gentzen sequent calculus (`fol_to_cnf_sequent`, with DNF computed via `¬ CNF(¬ matrix)` pushed to NNF), and wraps quantifiers cleanly.
- **`auto_prove` (`auto` command):** Runs axioms (`matches_any_axiom`) $\to$ safe quantifier stripping on $\Phi \Rightarrow \forall x\,\Psi$ / $\exists x\,\Phi \Rightarrow \Psi$ (as well as CNF-equivalent disjunctions $A \lor \forall x\,\Psi$ and $\neg \exists x\,\Phi \lor B$) checking freeness $\to$ `PC2` clause splitting via `fol_to_cnf_clauses`.
- **Deferred:** `Skolem`, `SkolemFunction`, `MguFinder`, `ResolutionProver`, `ResolutionRefutationProver`, and `ParamodulationProver` (`rr`/`rrp`) remain deferred per design plan.
