# 02. REPL, Application Context & Command Execution Lifecycle

This document models the top-level application container (`Application` & `AppContext`), command dispatch via `CommandRegistry`, integration with `UndoRedoManager`, and the REPL lifecycle.

## 1. Class Diagram: Top-Level Application & Command Pattern

```mermaid
classDiagram
    class Application {
        -AppContext ctx
        -CommandRegistry commandRegistry
        -WordSplitter splitter
        -UndoRedoManager undoRedoManager
        +runRepl()
        +executeLine(String line) CommandResult
    }

    class AppContext {
        +EnvironmentStack envStack
        +CommandHistory history
        +PermanentRecycleBin permBin
        +TempRecycleBin tempBin
        +ProofLog proofLog
        +IUserPromptService prompts
        +IStatePersistence statePersistence
        +IHistoryPersistence historyPersistence
    }

    class ProofLog {
        -List~LogEntry~ entries
        +append(LogEntry)
        +exportLog()
    }

    class CommandRegistry {
        <<see 09_commands_and_persistence.md>>
        +dispatch(List~String~ tokens, AppContext ctx) CommandResult
    }

    class ICommandHandler {
        <<interface>>
        +name() String
        +syntaxes() List~SyntaxPattern~
        +isUndoable() bool
        +execute(MatchedArgs args, AppContext ctx) CommandResult
    }

    Application *-- AppContext
    Application --> CommandRegistry : dispatches via
    Application --> UndoRedoManager : delegates undo/redo
    AppContext *-- ProofLog
    CommandRegistry *-- ICommandHandler
```

---

## 2. State Diagram: REPL Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Idle : Program Start (Init Root Environment with P,T,U,V,F,PF & ZFC/FOL rules)
    Idle --> ReadingInput : Prompt User
    ReadingInput --> Tokenizing : Input Received (terminated by newline)
    Tokenizing --> MatchingSyntax : UTF-8 Token List Built
    MatchingSyntax --> MatchError : Unknown Command or Syntax Mismatch
    MatchingSyntax --> ExecutingCommand : Unique SyntaxPattern Matched
    MatchError --> Idle : Report Error
    ExecutingCommand --> UpdatingHistory : Reversible Command Succeeded
    ExecutingCommand --> Idle : Meta-Command Succeeded (undo/redo/save/load/swap/restore/state/print/help)
    ExecutingCommand --> ExecutionError : Command Failed (e.g. "undefined primitive", parse error)
    ExecutionError --> Idle : Rollback Partial State & Report Error
    UpdatingHistory --> Idle : Clear TempRecycleBin, Record HistoryDelta, cursor++, ProofLog
    ExecutingCommand --> [*] : exit on Root Environment
```

---

## 3. Sequence Diagram: Executing a Reversible User Command

```mermaid
sequenceDiagram
    actor User
    participant REPL as Application (REPL)
    participant Split as WordSplitter
    participant Reg as CommandRegistry
    participant Cmd as ICommandHandler
    participant Env as EnvironmentStack
    participant Bin as Temp & Perm RecycleBins
    participant Hist as CommandHistory

    User->>REPL: Enters command line
    REPL->>Split: split(line)
    Split-->>REPL: vector<string> tokens
    REPL->>Reg: dispatch(tokens, ctx)
    Reg->>Cmd: match SyntaxPattern & execute(args, ctx)
    Cmd->>Env: read/mutate active frame (lex, parse, prove, etc.)
    alt Command destroys an object
        Cmd->>Bin: push destroyed record onto PermanentRecycleBin
    end
    Cmd-->>REPL: Success + CommandDelta
    REPL->>Bin: clear TempRecycleBin
    REPL->>Hist: truncate tail > cursor, push HistoryRecord, cursor++
    REPL-->>User: Print result / prompt
```

---

## 4. Implemented REPL Engine & Transaction Guard (`src/Commands.h/.cpp`, `src/main.cpp`)
- **`command_context` & `parsed_command`:** Holds `env_stack`, `command_history`, `expand_prompt_handler*`, `priority_prompt_fn`, and `ostream* out`; `parse_command_line` preserves command tokens containing symbols (`neg+`, `neg-`), extracts double-quoted signatures without breaking quotes, and keeps `raw_rest` for free-form definition/pattern commands (`cR`, `def_f`, `def_r`).
- **`CmdTxGuard` Rollback Guard:** Snapshots `symbol_table.size()`, `rule_table.size()`, `env_stack` size, and active frame `proven`/`assumed_vars`/`target` so any exception raised mid-command rolls back `env_stack`, global symbol/rule tables, `ast_table`, `long_names`, and `var_table` cleanly.
- **`run_repl`, `run_app` & `main.cpp`:** `main.cpp` calls `precompute()` and `run_app(std::cin, std::cout, "games")`, prompting between Creative Mode (`run_repl`) and Game Mode (game/level menus with `games/*.md` levels, `hint` command, disabled persistence/swap commands, per-level locks, root goal checking, and post-clear next-level/menu flow).
