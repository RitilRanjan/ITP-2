# 05. Definition Expander & Variable Capture LLD

This document models the `DefinitionExpander` module, responsible for expanding user-defined terms, formulas, functions, and relations inside other terms/formulas—including prompting for new variables and preventing variable capture.

## 1. Class Diagram: Definition Expander (DIP for Future UI/Web)

To keep the core prover decoupled from CLI I/O (`std::cin`/`std::cout`) so a future **Web UI** can plug in seamlessly, `DefinitionExpander` requests fresh variable names through an abstract `IVariableNameProvider` interface (Dependency Inversion Principle).

```mermaid
classDiagram
    class ExpansionMatch {
        -List~int~ treePath
        -int repetitionCount
        -Map~PlaceholderId, Node*~ standardBindings
        -Map~Pair~PlaceholderId, int~, Node*~ distinctBindings
    }

    class IDefinitionExpander {
        <<interface>>
        +findOccurrences(Node* target, RuleId defRuleId, IEnvironmentReader env) List~ExpansionMatch~
        +expandOccurrence(Node* target, ExpansionMatch match, IEnvironmentReader env) Node*
        +expandNthFromLeft(Node* target, RuleId defRuleId, int n, IEnvironmentReader env) Node*
    }

    class DefinitionExpander {
        -IVariableNameProvider varProvider
        -ICaptureChecker captureChecker
        +findOccurrences(Node* target, RuleId defRuleId, IEnvironmentReader env) List~ExpansionMatch~
        +expandOccurrence(Node* target, ExpansionMatch match, IEnvironmentReader env) Node*
        +expandNthFromLeft(Node* target, RuleId defRuleId, int n, IEnvironmentReader env) Node*
        -wrapInParensIfNeeded(Node* expanded) Node*
    }

    class IVariableNameProvider {
        <<interface>>
        +requestFreshVariableName(String promptContext, IEnvironmentReader env) Variable
    }

    class CliVariableNameProvider {
        +requestFreshVariableName(String promptContext, IEnvironmentReader env) Variable
    }

    class WebVariableNameProvider {
        <<future>>
        +requestFreshVariableName(String promptContext, IEnvironmentReader env) Variable
    }

    class ICaptureChecker {
        <<interface>>
        +wouldCapture(Variable candidate, LowLevelNode scope) bool
    }

    IDefinitionExpander <|.. DefinitionExpander
    DefinitionExpander ..> ExpansionMatch : produces & consumes
    DefinitionExpander --> IVariableNameProvider : requests fresh vars
    DefinitionExpander --> ICaptureChecker : validates no capture
    IVariableNameProvider <|.. CliVariableNameProvider
    IVariableNameProvider <|.. WebVariableNameProvider
```

### Expansion Rules & Safety
1. **Multi-Occurrence Selection:** `findOccurrences()` scans `target` left-to-right in preorder and returns every matching `ExpansionMatch` (along with its `repetitionCount` and placeholder bindings), allowing commands to expand a specific $n$-th occurrence from the left.
2. **Automatic Parenthesization:** Before splicing the instantiated definition AST into `target`, `wrapInParensIfNeeded()` encloses it in `( T )`, `( F )`, or `( PF )` if it is not already parenthesized—preventing operator-precedence shifts (e.g., `A ∧ R` where `A := P ∨ Q` becoming `(P ∨ Q) ∧ R` rather than `P ∨ (Q ∧ R)`).

---

## 2. Sequence Diagram: Expanding a Definition That Introduces a New Variable

Example: Expanding `pred(y)` where `pred(y) := ι x (succ(x) = y)` and `x` is a `VariablePlaceholder` present only in the definition.

```mermaid
sequenceDiagram
    actor User
    participant Cmd as ExpandCommand
    participant Exp as DefinitionExpander
    participant Env as IEnvironmentReader
    participant Prov as IVariableNameProvider
    participant Cap as ICaptureChecker

    Cmd->>Exp: expand(targetNode, "pred", env)
    Exp->>Env: lookupDefinition("pred")
    Env-->>Exp: Definition (has unbound VariablePlaceholder x)
    loop Until valid non-capturing variable name
        Exp->>Prov: requestFreshVariableName("x in pred", env)
        Prov->>User: Prompt for new variable name
        User-->>Prov: Inputs variable name (e.g. "z")
        Prov-->>Exp: Variable("z")
        Exp->>Cap: wouldCapture("z", targetNode)
        alt Capture detected
            Cap-->>Exp: true (reject & re-prompt)
        else Safe
            Cap-->>Exp: false
        end
    end
    Exp-->>Cmd: Expanded LowLevelNode with "z"
```
