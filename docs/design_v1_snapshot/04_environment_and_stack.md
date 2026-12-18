# 04. Environment & EnvironmentStack LLD

This document details the `Environment` data model, the `EnvironmentStack` (backed by a vector), read/write access segregation (ISP/DIP), and the lifecycle of scoped proof environments.

## 1. Class Diagram: Environment & Access Segregation (ISP + DIP)

To prevent lower environments from being accidentally mutated and to enforce stack invariants, consumers depend on segregated interfaces rather than raw `vector<Environment>` access.

```mermaid
classDiagram
    class IEnvironmentReader {
        <<interface>>
        +lookupVariable(name)
        +lookupTerm(name)
        +lookupPropVar(name)
        +getProvenFormulas()
        +getUnprovenFormulas()
        +getTargetFormula() Optional~Formula~
    }

    class IActiveEnvironmentWriter {
        <<interface>>
        +addVariable(var)
        +addTerm(term)
        +addPropVar(propVar)
        +addUnprovenFormula(formula)
        +markAsProven(formula)
        +modifyObject(id, spec)
        +deleteObject(id)
    }

    class EnvironmentStack {
        -Vector~Environment~ frames
        -uint64 nextRuleId
        -uint64 nextSymbolId
        +EnvironmentStack()
        +allocateRuleId() RuleId
        +allocateSymbolId() SymbolId
        +activeWriter() IActiveEnvironmentWriter
        +reader() IEnvironmentReader
        +pushWithTarget(Node target)
        +onTargetProven()
        +writeToLowerFrameSafe(frameIndex, mutation)
    }

    class Environment {
        -bool isRoot
        -Optional~Node~ targetFormula
        -SymbolRegistry symbols
        -FormulaAndDefStore formulasAndDefs
        -GrammarRegistry grammar
    }

    class GrammarRegistry {
        -Set~TerminalSymbol~ terminals
        -Set~NonTerminalSymbol~ nonTerminals
        -List~ProductionRule~ productionRules
    }

    class SymbolEntry {
        -SymbolId id
        -String nickname
        -Optional~String~ longName
        -SymbolKind kind
    }

    class SymbolRegistry {
        -List~SymbolEntry~ entries
    }

    class FormulaAndDefStore {
        -Map~SymbolId, Node~ definitions
        -Map~SymbolId, VariableSummary~ precomputedVars
        -List~Node~ provenPropFormulas
        -List~Node~ unprovenPropFormulas
        -List~Node~ provenFolFormulas
        -List~Node~ unprovenFolFormulas
    }

    EnvironmentStack *-- "1..*" Environment : owns (never empty)
    IEnvironmentReader <|.. EnvironmentStack : searches top-down
    IActiveEnvironmentWriter <|.. Environment : active top frame only
    Environment *-- SymbolRegistry
    SymbolRegistry *-- SymbolEntry
    Environment *-- FormulaAndDefStore
    Environment *-- GrammarRegistry
```

### Invariants Enforced by `EnvironmentStack`
1. **Non-Empty:** Initialized with 1 root (`isRoot = true`) environment that owns all **predefined symbols & production rules** (never deleted) and has **no** `targetFormula`.
2. **Target Formula Rule:** Every environment where `isRoot == false` has **exacty one** `targetFormula`.
3. **Topmost Active:** Normal Create/Modify/Delete operations only target `frames.back()` via `IActiveEnvironmentWriter`.
4. **Read-Only Lower Frames:** Frames `0 .. size-2` are exposed only through `IEnvironmentReader`, except via `writeToLowerFrameSafe(...)` which validates that no upper frame depends on the mutated/deleted item.
5. **RuleId & SymbolId Lifetime Invariant:** `EnvironmentStack` assigns globally unique `RuleId`s and `SymbolId`s via monotonic counters. Every `Node` in an environment $E$ only references IDs belonging to $E$ or a lower frame $E' \le E$, preventing dangling references.
6. **Active-Frame Delete/Modify Guard:** Deleting or modifying an object in the active environment is prohibited if any object in the active environment depends on it.
7. **Unique Nickname & Duplicate-Name Priority Invariant:** User-defined `nickname`s must be unique across visible scopes. Duplicate `Name` syntaxes (identical CFG RHS) are allowed only if each duplicate has a distinct `priority` (enforced via `IPriorityPromptProvider`).

---

## 2. State Diagram: Non-Root Environment Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Active : Pushed onto EnvironmentStack<br/>(with 1 Target Formula)
    Active --> Suspended : Child Environment pushed on top<br/>(becomes Read-Only)
    Suspended --> Active : Child Environment popped
    Active --> TargetProven : Target Formula marked Proven
    TargetProven --> [*] : Destroyed & Popped from Stack
```

---

## 3. Sequence Diagram: Proving a Target Formula & Popping

```mermaid
sequenceDiagram
    actor User
    participant Cmd as ICommand
    participant Stack as EnvironmentStack
    participant Top as Active Environment (Top)
    participant Parent as Parent Environment (Top - 1)

    User->>Cmd: Executes proof step
    Cmd->>Stack: activeWriter()
    Stack-->>Cmd: Top (IActiveEnvironmentWriter)
    Cmd->>Top: markAsProven(formula)
    alt formula == Top.targetFormula
        Top-->>Stack: notify TargetProven
        Stack->>Stack: pop & destroy Top
        Note over Stack,Parent: Parent becomes Active again
    end
```
