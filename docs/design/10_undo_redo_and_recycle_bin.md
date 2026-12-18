# 10. Undo / Redo, Dual Recycle Bins & Disk Swap LLD

This document models reversible command execution, the `CommandHistory` cursor, the `PermanentRecycleBin` and `TempRecycleBin`, and secondary-storage swapping (`swap x` / `restore x`).

## 1. Class Diagram: Command History, Recycle Bins & Swap Storage (SRP + DIP)

```mermaid
classDiagram
    class CommandHistory {
        -List~HistoryRecord~ records
        -uint cursor
        +push(HistoryRecord)
        +canUndo() bool
        +canRedo() bool
        +truncateAfterCursor()
    }

    class HistoryRecord {
        -String rawCommand
        -ICommandHandler* handler
        -CommandDelta deltaMetadata
    }

    class RecycleRecord {
        <<variant / polymorphic>>
        +DestroyedEnvironment (env metadata + popped entries/rules/defs)
        +DestroyedSymbolAndRule (popped symbol + rule + longName + def)
        +ReplacedAstOrProvenState (old AST or proven-set snapshot)
        +PriorityChangeBatch (list of RuleId, oldPriority, newPriority)
    }

    class PermanentRecycleBin {
        -Deque~RecycleRecord~ ramStack
        -uint swappedOutCount
        +pushTop(RecycleRecord)
        +popTop() Optional~RecycleRecord~
        +swapBottomToDisk(uint x, ISwapStorage)
        +restoreFromDisk(uint x, ISwapStorage)
    }

    class TempRecycleBin {
        -Stack~RecycleRecord~ stack
        +push(RecycleRecord)
        +pop() Optional~RecycleRecord~
        +clear()
    }

    class ISwapStorage {
        <<interface>>
        +appendBottomBatch(List~RecycleRecord~ records)
        +popLastBatch(uint x) List~RecycleRecord~
        +getSwapFilePath() String
    }

    class UndoRedoManager {
        +undo(AppContext ctx) CommandResult
        +redo(AppContext ctx) CommandResult
    }

    CommandHistory *-- HistoryRecord
    PermanentRecycleBin *-- RecycleRecord
    TempRecycleBin *-- RecycleRecord
    PermanentRecycleBin --> ISwapStorage : swaps lower layers (DIP)
    UndoRedoManager ..> CommandHistory
    UndoRedoManager ..> PermanentRecycleBin
    UndoRedoManager ..> TempRecycleBin
```

---

## 2. State Transitions: `undo` / `redo` / Normal Command

```mermaid
flowchart LR
    Normal["Normal Command Executed"] --> ClearTemp["Clear TempRecycleBin<br/>& Truncate History > cursor"]
    ClearTemp --> PushPerm["If object destroyed:<br/>Push to PermanentRecycleBin"]
    PushPerm --> AdvCursor["cursor++"]

    Undo["undo Command"] --> CheckZero{"cursor == 0?"}
    CheckZero -->|Yes| ErrUndo["Error: Nothing to undo"]
    CheckZero -->|No| UndoKind{"Command created<br/>or destroyed?"}
    UndoKind -->|Created| PushTemp["Destroy object &<br/>Push to TempRecycleBin"]
    UndoKind -->|Destroyed| PopPerm["Pop PermanentRecycleBin<br/>& Restore (check swap!)"]
    PushTemp --> DecCursor["cursor--"]
    PopPerm --> DecCursor

    Redo["redo Command"] --> CheckEnd{"cursor == size?"}
    CheckEnd -->|Yes| ErrRedo["Error: Nothing to redo"]
    CheckEnd -->|No| RedoKind{"Command created<br/>or destroyed?"}
    RedoKind -->|Created| PopTemp["Pop TempRecycleBin<br/>& Restore"]
    RedoKind -->|Destroyed| PushPerm2["Destroy object &<br/>Push to PermanentRecycleBin"]
    PopTemp --> IncCursor["cursor++"]
    PushPerm2 --> IncCursor
```

### Edge Cases & Invariants
1. **No `unsigned int` underflow:** `cursor == 0` blocks `undo`; `cursor == records.size()` blocks `redo`.
2. **Swap-out collision on `undo`:** If `undo` needs to pop from `PermanentRecycleBin` while `ramStack.empty()` and `swappedOutCount > 0`, `UndoRedoManager` reports that the record is swapped to disk (prompting/instructing `restore x`, or auto-restoring a batch).
3. **`std::deque` for `PermanentRecycleBin`:** Allows $O(1)$ `push_back`/`pop_back` for normal `undo`/`redo` AND $O(1)$ `pop_front`/`push_front` for `swap x` / `restore x` on the bottom layers.
4. **Meta-commands (`undo`, `redo`, `save`, `load`, `show`, `save_h`, `load_h`, `show_h`, `swap`, `restore`, `state`, `print`, `help`, `guide`):** Do **not** record into `undo_history` or clear `TempRecycleBin` (`load_h` resets `save_history` before replaying commands sequentially).
5. **Implemented C++ Modules (`src/RecycleBin.h/.cpp`, `src/Persistence.h/.cpp`):** Concrete `PermanentRecycleBin`, `TempRecycleBin`, `HistoryRecord`, `SavedSlice`, `undo_last_command`, `redo_next_command`, and `[uint64 len][payload][uint64 len]` reversible binary disk swap (`swap_bottom_to_disk`, `restore_from_disk`).
