# 07. Prover Architecture: Deductive System & ZFC Axioms LLD

This document models the two core proving modules: **DeductiveSystem** (first-order logic axioms and inference rules) and **ZfcAxiomSystem** (the 9 non-logical ZFC axioms and axiom schemas).

## 1. Class Diagram: Deductive System & ZFC Axiom Registries (OCP + DIP)

Using `IAxiom` and `IInferenceRule` interfaces with registries ensures **Open/Closed Principle**: each axiom (`E1`–`Q2`, `ZFC1`–`ZFC9`) and rule (`QR1`–`PC2`) is isolated in its own class and can be tested independently.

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

    %% Logical Axioms
    class AxiomE1 { <<t1 = t1 (read-only paren unwrap)>> }
    class AxiomE2 { <<congruence for terms (n>=0, flattened ∧, explicit+implicit)>> }
    class AxiomE3 { <<congruence for formulas (n>=0, flattened ∧, explicit+implicit)>> }
    class AxiomQ1 { <<∀x R1(x) ⇒ R2>> }
    class AxiomQ2 { <<R1 ⇒ ∃x R2(x)>> }

    %% Inference Rules
    class RuleQR1 { <<R1 ⇒ R2(x) ⊢ R1 ⇒ ∀x R2(x)>> }
    class RuleQR2 { <<R1(x) ⇒ R2 ⊢ ∃x R1(x) ⇒ R2>> }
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
