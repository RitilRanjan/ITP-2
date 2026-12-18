# 01. System Overview & Architecture

This document captures the high-level module boundaries, strict compile-time dependency direction (Dependency Inversion Principle), and the end-to-end data-flow pipeline of the **ZFC Interactive Theorem Prover (Terminal Edition)**.

## 1. Module & Compile-Time Dependency DAG

Arrows indicate **allowed dependencies** (`A --> B` means `A` may depend on `B`'s public interfaces). Cycles are strictly forbidden and enforced via CMake targets.

```mermaid
flowchart TD
    REPL["REPL & App Shell<br/>(AppContext, UndoRedoManager, Dual Recycle Bins, ProofLog)"]
    MATCH["Command Syntax Matcher<br/>(UTF-8 Tokenizer, CommandRegistry, SyntaxPattern)"]
    CMD["Command Layer<br/>(53 Commands, State/History Persistence, Swap Storage)"]
    PROVER["Prover Core<br/>(DeductiveSystem, ZfcAxiomSystem, AutoProver, Resolution & Paramodulation)"]
    EXP["Definition & Schema Expander<br/>(AST-to-AST Expansion, Capture Check, SchemaInstantiator)"]
    ASTOPS["AST Operations & Renderers<br/>(TreePrinter, TreeVisualizer, StatePrinter, VariableAnalyzer, Substitutor, PropSolvers)"]
    PARSER["Lexer & Aycock–Horspool Earley Parser<br/>(Dual-Mode Lexer, Disambiguator: Priority + Longest Left Operand)"]
    ENV["Environment & Global Tables<br/>(EnvironmentStack, GlobalSymbolTable, GlobalGrammarTable)"]
    NODE["Unified Node Tree<br/>(InternalNode / Skolem / LeafNode / SkolemFunction + RuleId + SymbolId)"]

    REPL --> MATCH
    MATCH --> CMD
    CMD --> PROVER
    CMD --> EXP
    CMD --> ASTOPS
    CMD --> PARSER
    CMD --> ENV
    PROVER --> ASTOPS
    PROVER --> ENV
    EXP --> ASTOPS
    EXP --> ENV
    ASTOPS --> NODE
    ASTOPS --> ENV
    PARSER --> ENV
    PARSER --> NODE
    ENV --> NODE
```

### Why This Structure Enforces SOLID
- **Single Responsibility (SRP):** Tokenizing/parsing (`PARSER`), unified tree data (`NODE`), symbol/grammar/scoped state (`ENV`), AST utilities/rendering (`ASTOPS`), macro expansion (`EXP`), logical verification (`PROVER`), and command dispatch/undo (`CMD`/`REPL`) each have one clear job.
- **Dependency Inversion (DIP):** UI-dependent prompts (`IUserPromptService`), formatting (`IColorFormatter`), persistence (`IStatePersistence`, `IHistoryPersistence`), and disk swap (`ISwapStorage`) are injected via abstract interfaces so a future Web UI can reuse the C++ core untouched.
- **Open/Closed (OCP):** New commands (`ICommandHandler`), axioms (`IAxiom`), inference rules (`IInferenceRule`), and AST visitors (`INodeVisitor`) plug into registries without editing existing dispatch logic.

---

## 2. End-to-End Data-Flow Pipeline

```mermaid
flowchart LR
    Input["User Input<br/>(REPL Line)"] --> Split["UTF-8 Word & Symbol Splitter<br/>([a-zA-Z0-9_]+ kept whole; symbols & multi-byte UTF-8 split)"]
    Split --> Syntax["Command Syntax Matcher<br/>(Simple, Name, Definition)"]
    Syntax --> Lexer["Dual-Mode Lexer<br/>(Name: register terminals + rule | Def: throw if unknown)"]
    Lexer --> Earley["Aycock–Horspool Earley Parser<br/>(GlobalGrammarTable + Priority & Longest-Left-Operand)"]
    Earley --> NodeTree["Unified Node Tree<br/>(Concrete Formula/Term or Macro Template with Placeholders)"]
    NodeTree --> CmdExec["ICommandHandler Execution<br/>(Mutates EnvironmentStack / Prover / RecycleBins)"]
    CmdExec --> Hist["Update CommandHistory (cursor++)<br/>& ProofLog"]
```
