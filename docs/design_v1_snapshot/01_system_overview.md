# 01. System Overview & Architecture

This document captures the high-level module boundaries, strict dependency direction (Dependency Inversion Principle), and the data-flow pipeline from user input to the ZFC prover.

## 1. Module & Compile-Time Dependency DAG

Arrows indicate **allowed dependencies** (`A --> B` means `A` may depend on `B`'s public interfaces). Cycles are strictly forbidden.

```mermaid
flowchart TD
    REPL["REPL & App Shell<br/>(CommandHistory, ProofLog, Main Loop)"]
    MATCH["Command Syntax Matcher<br/>(UTF-8 Tokenizer, CommandRegistry, SyntaxPattern)"]
    CMD["Command Layer<br/>(Create, Modify, Delete, Utility Commands)"]
    PROVER["Prover Core<br/>(DeductiveSystem, ZfcAxiomSystem, Resolution & Paramodulation)"]
    ENV["Environment Stack<br/>(EnvironmentStack, Symbols, Grammar, Formulas)"]
    EXP["Definition Expander<br/>(Expansion, Capture Check, IVariableNameProvider)"]
    ASTOPS["AST Operations & Pretty-Printer<br/>(TreePrinter, VariableAnalyzer, Substitutor, Matchers, PropSolvers)"]
    PARSER["High-Level Lexer & Earley Parser<br/>(Dual-Mode Lexer, CFG, Priorities & Tie-Breakers)"]
    HLL["High-Level Language & CFG<br/>(9 Placeholders, Production Rules)"]
    NODE["Unified Node Tree (Low-Level Language)<br/>(InternalNode / LeafNode + RuleId + SymbolId)"]

    REPL --> MATCH
    MATCH --> CMD
    CMD --> PROVER
    CMD --> ENV
    CMD --> EXP
    CMD --> ASTOPS
    CMD --> PARSER
    PROVER --> ASTOPS
    PROVER --> ENV
    ASTOPS --> NODE
    ASTOPS --> ENV
    EXP --> NODE
    EXP --> ASTOPS
    EXP --> ENV
    PARSER --> HLL
    PARSER --> NODE
    ENV --> NODE
```

### Why This Structure Supports SOLID
- **Single Responsibility (SRP):** Parsing (`PARSER`), surface syntax (`HLL`), core ZFC logic (`LLL`), translation (`TRANS`), and session state (`REPL`/`ENV`) are isolated.
- **Dependency Inversion (DIP):** `ENV` (the prover) only knows about `LLL` (Low-Level Language). It has zero knowledge of Earley parsing, CFG priorities, or the REPL.

---

## 2. Data-Flow Pipeline (Input to Prover)

```mermaid
flowchart LR
    Input["User Input<br/>(REPL Line)"] --> History["Append to<br/>CommandHistory"]
    Input --> Split["Word Splitter<br/>(UTF-8 & Symbols)"]
    Split --> Syntax["Syntax Pattern Matcher<br/>(Simple, Name, Definition)"]
    Syntax --> Lexer["Dual-Mode Lexer<br/>(Name Mode vs Definition Mode)"]
    Lexer --> Earley["Earley Parser<br/>(Active + Inherited CFG)"]
    Earley --> Disambig["Priority & Tie-Breaker<br/>Disambiguator"]
    Disambig --> NodeTree["Unified Node Tree<br/>(InternalNode / LeafNode)"]
    NodeTree --> Prover["Environment & Prover<br/>(Updates EnvironmentStack)"]
    Prover --> Log["Append to<br/>ProofLog"]
```
