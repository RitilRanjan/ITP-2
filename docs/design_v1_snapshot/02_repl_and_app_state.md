# 02. REPL, Application State & Commands

This document models the top-level program state, command execution (via the Command Pattern for Open/Closed compliance), and the REPL lifecycle.

## 1. Class Diagram: Top-Level Application & Command Pattern

```mermaid
classDiagram
    class Application {
        -CommandHistory history
        -ProofLog proofLog
        -EnvironmentStack envStack
        -IEarleyParser parser
        -ICommandFactory commandFactory
        +runRepl()
    }

    class CommandHistory {
        -List~String~ entries
        +record(rawInput)
        +getAll()
    }

    class ProofLog {
        -List~LogEntry~ entries
        +append(entry)
        +exportLog()
    }

    class EnvironmentStack {
        -Vector~Environment~ frames
        +active() Environment
        +readOnlyView() IEnvironmentReader
        +pushSubEnvironment(targetFormula)
        +popIfTargetProven()
    }

    class Environment {
        <<see 04_environment_and_stack.md>>
    }

    class ICommand {
        <<interface>>
        +execute(EnvironmentStack, ProofLog) Result
    }

    class CreateObjectCommand {
        +execute(EnvironmentStack, ProofLog) Result
    }
    class ModifyObjectCommand {
        +execute(EnvironmentStack, ProofLog) Result
    }
    class DeleteObjectCommand {
        +execute(EnvironmentStack, ProofLog) Result
    }
    class UtilityCommand {
        +execute(EnvironmentStack, ProofLog) Result
    }

    Application *-- CommandHistory
    Application *-- ProofLog
    Application *-- EnvironmentStack
    Application --> ICommand : dispatches
    EnvironmentStack o-- Environment : manages
    ICommand <|.. CreateObjectCommand
    ICommand <|.. ModifyObjectCommand
    ICommand <|.. DeleteObjectCommand
    ICommand <|.. UtilityCommand
```

---

## 2. State Diagram: REPL Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Idle : Program Start (Init EnvStack)
    Idle --> ReadingInput : Prompt User
    ReadingInput --> Parsing : Input Received (Record in CommandHistory)
    Parsing --> Disambiguating : Earley Chart Built
    Disambiguating --> ParseError : No Valid Parse / Unresolved Ambiguity
    Disambiguating --> ExecutingCommand : Unique Parse Tree Built
    ParseError --> Idle : Report Error
    ExecutingCommand --> UpdatingState : Command Succeeded
    ExecutingCommand --> ExecutionError : Command Failed
    ExecutionError --> Idle : Report Error
    UpdatingState --> Idle : Update EnvironmentStack & ProofLog
    ExecutingCommand --> [*] : Exit Utility Command
```

---

## 3. Sequence Diagram: Executing a User Command

```mermaid
sequenceDiagram
    actor User
    participant REPL as Application (REPL)
    participant Hist as CommandHistory
    participant Parser as EarleyParser
    participant Cmd as ICommand
    participant Env as EnvironmentStack
    participant Log as ProofLog

    User->>REPL: Enters command string
    REPL->>Hist: record(input)
    REPL->>Parser: parse(input)
    Parser-->>REPL: Unique ParseTree (or Error)
    REPL->>Cmd: execute(Env, Log)
    Cmd->>Env: read/mutate current Environment
    Cmd->>Log: append(proof/action step)
    Cmd-->>REPL: ExecutionResult
    REPL-->>User: Display output / prompt
```
