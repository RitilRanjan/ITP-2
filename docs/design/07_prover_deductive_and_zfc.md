# 07. Prover Architecture: Deductive System & ZFC Axioms LLD

This document models the two core proving modules: **DeductiveSystem** (first-order logic axioms and inference rules) and **ZfcAxiomSystem** (the 9 non-logical ZFC axioms and axiom schemas).

## 1. Class Diagram: Deductive System & ZFC Axiom Registries (OCP + DIP)

Using `IAxiom` and `IInferenceRule` interfaces with registries ensures **Open/Closed Principle**: each axiom (`E1`–`Q2`, `ZFC1`–`ZFC9`) and rule (`QR1`–`QR2`, `PC1`–`PC2`) is isolated in its own class and can be tested independently.

```mermaid
classDiagram
    class IAxiom {
        <<interface>>
        +name() String
        +matches(Node formula, IEnvironmentReader env) bool
    }

    class IInferenceRule {
        <<interface>>
        +name() String
        +entails(List~Node*~ premises, Node conclusion, IEnvironmentReader env) bool
    }

    class DeductiveSystem {
        -List~IAxiom*~ logicalAxioms
        -List~IInferenceRule*~ inferenceRules
        +isLogicalAxiom(Node formula, IEnvironmentReader env) bool
        +canDeduce(List~Node*~ premises, Node conclusion, IEnvironmentReader env) bool
    }

    class ZfcAxiomSystem {
        -List~IAxiom*~ zfcAxioms
        +isZfcAxiom(Node formula, IEnvironmentReader env) bool
    }

    class SchemaInstantiator {
        +areNamesSimilar(SymbolId schemaId, SymbolId concreteId, IEnvironmentReader env) bool
        +instantiateTheoremSchema(Node* provenSchemaFormula, SymbolId schemaId, SymbolId concreteId, IEnvironmentReader env) Result~Node*~
    }

    class AutoProver {
        -DeductiveSystem deductive
        -ZfcAxiomSystem zfc
        +tryProve(Node* formula, IEnvironmentReader env) bool
    }

    %% Logical Axioms
    class AxiomE1 { <<t1 = t1 (read-only paren unwrap)>> }
    class AxiomE2 { <<congruence for terms (n>=0, flattened ∧, explicit+implicit)>> }
    class AxiomE3 { <<congruence for formulas (n>=0, flattened ∧, explicit+implicit)>> }
    class AxiomQ1 { <<∀x R1(x) ⇒ R2>> }
    class AxiomQ2 { <<R1 ⇒ ∃x R2(x)>> }

    %% Inference Rules
    class RuleQR1 { <<Φ ⇒ Ψ(y) ⊢ Φ ⇒ ∀x Ψ(x) iff y ∈ nv, ∉ assumedFreeVars, ∉ free(Φ), ∉ free(∀x Ψ(x))>> }
    class RuleQR2 { <<Ψ(y) ⇒ Φ ⊢ ∃x Ψ(x) ⇒ Φ iff y ∈ nv, ∉ assumedFreeVars, ∉ free(Φ), ∉ free(∃x Ψ(x))>> }
    class RulePC1 { <<Propositional Truth Table (subsumes MP)>> }
    class RulePC2 { <<Propositional Gentzen Sequent Calculus (subsumes MP)>> }

    %% ZFC Axioms (9)
    class ZfcAxioms1to9 {
        <<9 Classes: Extensionality, Pairing, Union, PowerSet, Infinity, Foundation, Choice, Separation, Replacement>>
    }

    DeductiveSystem *-- IAxiom
    DeductiveSystem *-- IInferenceRule
    ZfcAxiomSystem *-- IAxiom

    IAxiom <|.. AxiomE1
    IAxiom <|.. AxiomE2
    IAxiom <|.. AxiomE3
    IAxiom <|.. AxiomQ1
    IAxiom <|.. AxiomQ2
    IAxiom <|.. ZfcAxioms1to9

    IInferenceRule <|.. RuleQR1
    IInferenceRule <|.. RuleQR2
    IInferenceRule <|.. RulePC1
    IInferenceRule <|.. RulePC2
```

---

## 2. Sequence Diagram: Verifying a Deduction Step (`PC1` / `PC2`)

```mermaid
sequenceDiagram
    actor User
    participant Cmd as ProveCommand
    participant Ded as DeductiveSystem
    participant Rule as RulePC1 / RulePC2
    participant Abs as PropositionalAbstractor
    participant Solver as TruthTable / GentzenSequent

    User->>Cmd: Deduce conclusion C from premises [P1..Pn]
    Cmd->>Ded: canDeduce([P1..Pn], C, env)
    Ded->>Rule: entails([P1..Pn], C, env)
    Rule->>Rule: Build (P1 ∧ ... ∧ Pn) ⇒ C
    Rule->>Abs: toPropositionalForm(implication, env)
    Abs-->>Rule: PropNode (distinct relations & quantifiers -> distinct PropVars)
    Rule->>Solver: isTautology(PropNode)
    Solver-->>Rule: true / false
    Rule-->>Ded: result
    Ded-->>Cmd: mark C as Proven if true
```

---

## 3. Actual C++ Implementation & Verification Flow (`src/Prover.h`, `src/Prover.cpp`)

In `src/`, every logical axiom, inference rule, and ZFC axiom/schema is exposed as a clean predicate returning `bool` (plus unified string dispatchers for REPL commands `ua`, `ir`, `apply`, and `auto`), keeping prover logic stateless and decoupled from REPL I/O.

```mermaid
flowchart TD
    Dispatch["Dispatchers: check_axiom / check_inference_rule / matches_any_axiom"]
    LogAx["Logical Axioms: axiom_E1, axiom_E2, axiom_E3, axiom_Q1, axiom_Q2"]
    InfRule["Inference Rules: rule_QR1, rule_QR2, rule_PC / rule_PC1, rule_PC2"]
    ZfcAx["9 ZFC Axioms: extension, regularity, specification, pairing, union, power, infinity, replacement, choice"]
    Matchers["AST Structural Matchers: unwrap_f, unwrap_term_chain, match_congruence_rec, match_q_subst, match_phi_alpha_rec"]
    PropMod["PropAbstraction: to_propositional_form, is_tautology_truth_table, is_tautology_sequent"]
    AstMod["AST Helpers: ast_equals, analyze_variables, var_table, ast_table"]

    Dispatch --> LogAx
    Dispatch --> InfRule
    Dispatch --> ZfcAx
    LogAx --> Matchers
    ZfcAx --> Matchers
    InfRule -->|"QR1 / QR2"| Matchers
    InfRule -->|"PC / PC2"| PropMod
    Matchers --> AstMod
```

### Exact Recovery Rules & Soundness Invariants
1. **Unwrapping & Zero-Ary Definitions:**
   - `unwrap_f` strips `P -> ...` and redundant `( ... )`.
   - `unwrap_term_chain` also strips pure single-child grammar chain rules (`T -> U`, `T -> V`, `V -> var_leaf`) while leaving 0-ary user constants/macros (e.g., `U -> k0`) intact.
   - `zero_ary_def_id` resolves 0-ary symbols in `ast_table` only if `!has_placeholders(def)`, enabling implicit-variable matching in `E2`, `E3`, `Q1`, `Q2`, `QR1`, and `QR2`.
   - `=` and `∈` are resolved dynamically via `symbol_map` (returning `false` cleanly if undefined).
2. **`E1`–`E3` (`axiom_E1`, `axiom_E2`, `axiom_E3`):**
   - `E1`: `t1 = t2` with `ast_equals(unwrap_term_chain(t1), unwrap_term_chain(t2), true)`.
   - `E2` / `E3`: Supports $n = 0$ directly (`t1 = t2` for `E2`, `R1 ⇒ R2` for `E3`) and $n \ge 1$ by flattening top-level `∧` into variable pairs `(xi, yi)` (both must be `nv`/`av`). `match_congruence_rec` permits partial congruence (`ast_equals` shortcuts cleanly), forbids replacing bound variables (`binders`), checks capture both by explicit binders and enclosing parameterized macro `var_table` bound sets (`macro_bound`), and expands 0-ary `ast_table` symbols when sides differ.
3. **`Q1`–`Q2` (`axiom_Q1`, `axiom_Q2`) & `match_q_subst`:**
   - Unlike `E2`/`E3`, quantifier elimination/introduction requires **total** replacement of every free occurrence of `x` with a single term `t` (`is_term_node` rejects formula instantiations).
   - Tracks `saw_unchanged_x_subtree`: if an unexpanded macro with free `x` matched identically, succeeds only if `t` is empty or `x` itself.
   - Unions `(binders ∪ macro_bound)` at all replacement sites into `forbidden_captured` and rejects if any explicit or implicit free variable of `deduced_t` appears in `forbidden_captured`.
4. **Inference Rules (`rule_QR1`, `rule_QR2`, `rule_PC`, `rule_PC1`, `rule_PC2`):**
   - `rule_QR1(premises, conclusion, assumed_vars = {})`: Requires `premises.size() == 1`, premise `Φ ⇒ Ψ(y)`, and conclusion `Φ ⇒ ∀x Ψ(x)` (matching `Φ` structurally with `ast_equals`), where: (a) `y` (for vacuous or non-vacuous generalization via `match_q_subst`) is a single variable of type `stype::nv`, (b) `!assumed_vars.count(y)`, (c) `!is_free_in_ast(y, Φ)` (and for vacuous generalization, `!is_free_in_ast(x, Φ)`), and (d) `!is_free_in_ast(y, ∀x Ψ(x))`.
   - `rule_QR2(premises, conclusion, assumed_vars = {})`: Symmetric existential introduction on the antecedent: requires premise `Ψ(y) ⇒ Φ` and conclusion `(∃x Ψ(x)) ⇒ Φ` under the exact same conditions on `y` (`stype::nv`, `!assumed_vars.count(y)`, `!is_free_in_ast(y, Φ)`, `!is_free_in_ast(y, ∃x Ψ(x))`). Note: Standalone `∀x` proofs remain cleanly supported by `mission` + `intro`.
   - `rule_PC` / `rule_PC1` / `rule_PC2`: Accepts 0 or more premises and supports both `F` and `PF` formulas, building `(P1 ∧ ... ∧ Pn) ⇒ C` (or `C` when $n = 0$) and checking validity via `to_propositional_form` + `is_tautology_truth_table` / `is_tautology_sequent`.
5. **The 9 ZFC Axioms & Schemas (Primitive `{∈, =}` Formulation):**
   - **Invariant:** Axioms never expand or trust unverified user macros like `"⊆"`; all 9 verify pure FOL primitive structure and pairwise distinct bound variables (`distinct_vars`).
   - **`zfc_extension`:** `∀x ∀y ((∀z (z ∈ x ⇔ z ∈ y)) ⇒ x = y)` or `⇔` (either `x = y` / `y = x`).
   - **`zfc_regularity`:** `∀x (NonEmpty(x) ⇒ ∃y (y ∈ x ∧ Disjoint(y, x)))`, matching `∃a (a ∈ x)` or `¬∀a ¬(a ∈ x)`, and 4 standard `Disjoint` encodings (`¬∃z (z ∈ y ∧ z ∈ x)`, `∀z ¬(...)`, `∀z (z ∈ y ⇒ ¬(z ∈ x))`, or symmetric).
   - **`zfc_specification`:** Optional outer parameter closure `∀p1...∀pk` around `∀A ∃B ∀x (x ∈ B ⇔ (x ∈ A ∧ φ))` (conjuncts/biconditional sides in either order), strictly enforcing **`!is_free_in_ast(B, φ)`** (both explicit & implicit free vars).
   - **`zfc_pairing`:** Accepts both weak pairing `∀x ∀y ∃z (x ∈ z ∧ y ∈ z)` and exact pairing `∀x ∀y ∃z ∀w (w ∈ z ⇔ (w = x ∨ w = y))`.
   - **`zfc_union`:** Accepts exact union `∀F ∃U ∀x (x ∈ U ⇔ ∃Y (Y ∈ F ∧ x ∈ Y))` and both weak forms `∀Y ∀x ((Y ∈ F ∧ x ∈ Y) ⇒ x ∈ U)` / `∀Y (Y ∈ F ⇒ ∀x (x ∈ Y ⇒ x ∈ U))`.
   - **`zfc_power`:** Accepts exact `∀X ∃P ∀Y (Y ∈ P ⇔ ∀z (z ∈ Y ⇒ z ∈ X))` and weak `∀z (...) ⇒ Y ∈ P`.
   - **`zfc_infinity`:** Accepts `∃I (Base(I) ∧ Step(I))` (conjuncts either order), `Empty(e)` via `∀z ¬(z ∈ e)` or `¬∃z (z ∈ e)`, and `Step(I)` with either von Neumann successor `∀w (w ∈ y ⇔ (w ∈ x ∨ w = x))` or Zermelo singleton `∀w (w ∈ y ⇔ w = x)`.
   - **`zfc_replacement`:** Optional outer parameter closure `∀p1...∀pk`. Supports both Kunen `∀x (x ∈ A ⇒ ∃!y φ(x, y))` and Enderton/global `∀x ∀y ∀z ((x ∈ A ∧ φ(x, y) ∧ φ(x, z)) ⇒ y = z)` (plus `∀A` inside consequent when `A ∉ free(φ)`). Splits top-level `∧` binary-wise (so compound conjunctive `φ` is never broken apart), enforces `!is_free_in_ast(B, φ)`, and verifies `[cx := nx, cy := ny] φ` cleanly without variable capture or free-variable merge via simultaneous `match_phi_alpha_rec`.
   - **`zfc_choice`:** Zermelo pairwise-disjoint choice set: `∀F ((NonEmptyFamily(F) ∧ PairwiseDisjoint(F)) ⇒ ∃C (UniqueChoicePerSet(F, C) [∧ SubsetOfUnion(F, C)]))`, supporting direct/nested/contrapositive disjointness and both `∃c ((c ∈ X ∧ c ∈ C) ∧ ∀d ((d ∈ X ∧ d ∈ C) ⇒ d = c))` and `∃c ∀d ((d ∈ X ∧ d ∈ C) ⇔ d = c)` while requiring strict uniqueness (`∃!c`) and verifying `∃X ((X ∈ F) ∧ (u ∈ X))` when `C ⊆ ⋃F` is present.

## 5. Multi-Theory Dispatch & Peano Arithmetic (`PA1`, `PA2`, `PA_ind`)
- **`current_theory` Gating (`src/Prover.cpp`, `src/GraphSearch.cpp`):**
  - `FOL` enables only logical axioms (`E1`–`E3`, `Q1`, `Q2`) and inference rules (`QR1`, `QR2`, `PC`/`PC1`, `PC2`). Calling `check_zfc_axiom` or `check_pa_axiom` outside its theory throws a runtime error.
  - `ZFC` adds the 9 ZFC axioms/schemas above and `∈`.
  - `PA` adds constant `0`, unary successor `S` (`T -> 0 | S T`), and three Peano checkers:
    - **`pa_1` (`PA1`):** `∀x ¬(S x = 0)` (or `¬(0 = S x)`).
    - **`pa_2` (`PA2`):** `∀x ∀y (S x = S y ⇒ x = y)` ($x \neq y$).
    - **`pa_ind` (`PA_ind`):** First-order induction schema `[∀p...] ((Φ(0) ∧ ∀y (Φ(y) ⇒ Φ(S y))) ⇒ ∀x Φ(x))` verified via capture-free substitution (`substitute_term_for_var`) and α-safe structural equality.
- **Dovetailing Graph Search (`src/GraphSearch.h/.cpp`):** Interleaves iterative depth term/formula generation with unlocked axiom checks (filtered by `current_theory` and `GraphSearchConfig::locked_axioms`), `PC`/`PC2`, and forward deductive closure slices (`MP`, `Q1`, `QR1`/`QR2`, conjunction/biconditional/double-negation/syllogism) under strict time and structure limits.
