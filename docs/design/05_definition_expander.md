# 05. Definition Expander & Variable Capture LLD

This document models the `DefinitionExpander` module, responsible for AST-to-AST expansion of **Function Macros** and **Relation Macros** inside larger terms/formulas—including repetition matching, prompting for unbound placeholders, and preventing variable capture.

## 1. Class Diagram: AST-to-AST Definition Expander (DIP for Future UI/Web)

To keep the core prover decoupled from CLI I/O (`std::cin`/`std::cout`) so a future **Web UI** can plug in seamlessly, `DefinitionExpander` requests nicknames for unbound placeholders through an abstract `IPlaceholderPromptProvider` interface (Dependency Inversion Principle).

```mermaid
classDiagram
    class ExpansionMatch {
        -List~int~ treePath
        -Map~SymbolId, int~ repetitionCounts
        -Map~SymbolId, Node*~ standardBindings
        -Map~SymbolId, List~Node*~~ distinctSequences
    }

    class IDefinitionExpander {
        <<interface>>
        +findOccurrences(Node* target, SymbolId macroId, IEnvironmentReader env) List~ExpansionMatch~
        +expandOccurrence(Node* target, ExpansionMatch match, IEnvironmentReader env) Node*
        +expandNthFromLeft(Node* target, SymbolId macroId, int n, IEnvironmentReader env) Node*
        +matchesUnfolding(Node* folded, Node* unfolded, Optional~SymbolId~ macroId, Optional~int~ n, IEnvironmentReader env) bool
    }

    class DefinitionExpander {
        -IPlaceholderPromptProvider promptProvider
        -ICaptureChecker captureChecker
        +findOccurrences(Node* target, SymbolId macroId, IEnvironmentReader env) List~ExpansionMatch~
        +expandOccurrence(Node* target, ExpansionMatch match, IEnvironmentReader env) Node*
        +expandNthFromLeft(Node* target, SymbolId macroId, int n, IEnvironmentReader env) Node*
    }

    class IPlaceholderPromptProvider {
        <<interface>>
        +requestObjectNickname(SymbolId placeholderId, SymbolKind expectedKind, IEnvironmentReader env) SymbolId
    }

    class CliPlaceholderPromptProvider {
        +requestObjectNickname(SymbolId placeholderId, SymbolKind expectedKind, IEnvironmentReader env) SymbolId
    }

    class WebPlaceholderPromptProvider {
        <<future>>
        +requestObjectNickname(SymbolId placeholderId, SymbolKind expectedKind, IEnvironmentReader env) SymbolId
    }

    class ICaptureChecker {
        <<interface>>
        +wouldCapture(SymbolId candidateVar, Node* scope) bool
    }

    IDefinitionExpander <|.. DefinitionExpander
    DefinitionExpander ..> ExpansionMatch : produces & consumes
    DefinitionExpander --> IPlaceholderPromptProvider : prompts for unbound placeholders
    DefinitionExpander --> ICaptureChecker : validates no capture
    IPlaceholderPromptProvider <|.. CliPlaceholderPromptProvider
    IPlaceholderPromptProvider <|.. WebPlaceholderPromptProvider
```

### Expansion Rules & Safety
1. **Pure Subtree Replacement (No Parentheses Needed):** Because `DefinitionExpander` operates directly on `Node` ASTs and replaces the matched subtree in place, operator precedence is already preserved by tree structure—no parentheses need to be inserted.
2. **Multi-Occurrence & Consistency Check:** `findOccurrences()` scans `target` left-to-right in preorder. If the same standard placeholder appears multiple times in `Name`, it checks structural equality (`AstComparator::equals`) across all bound subtrees and rejects inconsistent matches.
3. **Non-Variable Term & Repetition Matching:** During matching, `NonVarTermPlaceholder` rejects bare `LeafNode(Variable)` bindings. For each `RepetitionPlaceholder`, `findOccurrences()` enumerates feasible repetition counts $k \in [0, K_{\max}]$ bounded by the finite target AST size, recording each valid match. Regular placeholders map to a single `Node*`, while each `Distinct` placeholder maps to an ordered **sequence** (`List<Node*>`) of length $k$; if a `Distinct` placeholder appears multiple times within the *same* repetition pattern, all occurrences in repetition instance $i$ must match structurally equal subtrees.
4. **Unbound Placeholders & Bidirectional Macro Capture Checks:**
   - Any placeholder in `Definition` not bound by `Name` triggers `IPlaceholderPromptProvider` to obtain an object nickname from the user.
   - `ICaptureChecker` verifies **both** capture directions before splicing:
     1. *Outer binder $\to$ Macro free vars:* No enclosing binder (`∀, ∃, ε, ι`) above the expansion site in `target` may bind a free variable of the macro's definition (or a newly prompted variable).
     2. *Macro internal binder $\to$ Argument free vars:* No internal binder inside `Definition` above a placeholder `p` may bind any free variable (`explicitFree ∪ implicitFree`) of the argument subtree bound to `p`.

---

## 2. Sequence Diagram: Expanding a Definition That Introduces a New Variable

Example: Expanding `pred(y)` where `pred(y) := ι x (succ(x) = y)` and `x` is a `VariablePlaceholder` present only in the definition.

```mermaid
sequenceDiagram
    actor User
    participant Cmd as FoldCommand
    participant Exp as DefinitionExpander
    participant Env as IEnvironmentReader
    participant Prov as IPlaceholderPromptProvider
    participant Cap as ICaptureChecker

    Cmd->>Exp: expandNthFromLeft(targetNode, "pred", 1, env)
    Exp->>Env: lookupDefinition("pred")
    Env-->>Exp: Definition AST (contains unbound VariablePlaceholder x)
    loop Until valid non-capturing variable nickname
        Exp->>Prov: requestObjectNickname(x, NaturalVariable, env)
        Prov->>User: Prompt for object nickname
        User-->>Prov: Inputs nickname (e.g. "z")
        Prov-->>Exp: SymbolId("z")
        Exp->>Cap: wouldCapture("z", targetNode)
        alt Capture detected
            Cap-->>Exp: true (reject & re-prompt)
        else Safe
            Cap-->>Exp: false
        end
    end
    Exp-->>Cmd: Expanded Node* subtree with "z"
```

---

## 3. Actual C++ Implementation (`src/DefinitionExpander.h`, `src/DefinitionExpander.cpp`)

```mermaid
flowchart TD
    Find["find_macro_occurrences(target, macro_id)"]
    Match["Match in->rule_id == symbol_to_rule[macro_id]; read origin_placeholder & cR spines"]
    HasRep{"raw_macro_defs has macro_id?"}
    Unroll["Unroll every cR k times with RAII __rep_* temps, parse_tokens"]
    StaticAst["Use pre-parsed ast_table[macro_id]"]
    Prompt["Prompt unbound pv/pt/pu/pf via expand_prompt_handler (Idea A)"]
    CapCheck["Check bidirectional capture; confirm on user-introduced capture"]
    Splice["Instantiate placeholders, coalesce T->U wrappers, splice into target"]

    Find --> Match --> HasRep
    HasRep -->|"Yes"| Unroll --> Prompt
    HasRep -->|"No"| StaticAst --> Prompt
    Prompt --> CapCheck --> Splice
```

### Concrete Design Rules & Invariants
1. **Repetition Invariants:**
   - A `RepetitionPlaceholder` (`cR`) is allowed in `Definition` **only** if `Name` also contains at least one `cR`, and **all** `cR`s in `Name` and `Definition` of the macro must have the same repetition count $k$.
   - `Distinct` placeholders (`dv, du, dt, df`) are forbidden outside `cR` patterns and cannot be prompted in `Definition`.
   - When `Definition` contains `cR`, `register_macro` stores the unparsed string directly in `raw_macro_defs[macro_id]` without parsing at creation time. Parsing happens once during expansion (with RAII temporary placeholders `TempRepBindingsGuard`); if parsing fails after unrolling, it throws `"parsing of expanded term/formula failed"`. (The command layer recomputes `var_table` afresh on expanded formulas.)
2. **Matching via `rule_id` + `origin_placeholder`:**
   - `find_macro_occurrences` scans `target` left-to-right in preorder for `in->rule_id == symbol_to_rule[macro_id]` (or 0-ary `leaf`), collects `standard_bindings` and `distinct_sequences` using `node::origin_placeholder` and `collect_rep_spine`, checks equal repetition count $k$ across all `cR`s in `Name`, and enforces `NonVarTermPlaceholder` (`pu`/`du`) rejection of bare `nv`/`av` leaves.
3. **Interactive Prompts (Idea A) & Capture Confirmation:**
   - Unbound non-distinct placeholders (`pv, pt, pu, pf`) prompt through `expand_prompt_handler` (`cli_expand_prompt_handler` or test mocks). Existing nicknames, inline expressions (`T`/`U`/`F`), or brand-new nicknames (creating `nv`, `c`, or `r` + rule cleanly without iterator invalidation) are all accepted.
   - If a user-entered replacement causes variable capture, the expander prompts `"it will lead to variable capture so satisfiability will be changed. Proceed?"` — proceeding with `satisfiability_changed = true` on `yes`, or re-prompting on `no`.
4. **AST Wrapper Coalescing & Non-Interactive `unfold`:**
   - When a `U`-macro's `Definition` is `T`-rooted (e.g. `ι v1 ...`), `replace_at_path` and `expand_all_postorder_rec` coalesce the parent `T -> U` wrapper so the resulting AST matches `parse_definition` identically under `unwrap = false`.
   - `matches_unfolding(folded, unfolded, macro_id, nth)` non-interactively unifies any unbound placeholders against `unfolded` via `UnfoldAutoPrompt` and returns `true` iff `!satisfiability_changed && ast_equals(res, unfolded, false)`.
