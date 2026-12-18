# Antigravity ITP — Mathematician's User Manual

Welcome to **Antigravity ITP**, an interactive proof assistant built for **Zermelo–Fraenkel Set Theory with Choice (ZFC)**.

You do **not** need any programming background to use this tool. You interact with it in a mathematical workspace by typing short commands—defining symbols, writing formulas in natural mathematical notation (including Greek letters and Unicode symbols), opening sub-proofs just like on paper, and letting the prover verify every logical step.

---

## 1. Core Concepts (No Programming Jargon)

### Your Workspace & Sub-Proofs (Environments)
Think of your workspace as a stack of sheets of paper:
- **The Main Sheet (Root Workspace):** Where your global definitions, axioms, and proven theorems live.
- **Scratch Sheets (Sub-Proofs):** Whenever you start a sub-proof (for example, using `mission` or `contra` for proof by contradiction), you place a fresh sheet on top of the stack with **one target statement** to prove.
  - You can freely read everything from the sheets below.
  - New scratch definitions and assumptions stay on your current top sheet.
  - **Automatic Completion:** The moment your target statement is proven, that scratch sheet is automatically closed and your proven result is recorded on the sheet below!
  - If you abandon a sub-proof with `exit`, the scratch sheet is discarded without marking its target proven.

### Built-In Formal Theories & Symbols
At startup in Creative Mode, you choose one of three formal theories:
- **`FOL` (First-Order Logic):** Logic connectives (`¬`, `∧`, `∨`, `⇒`, `⇔`, `⊤`, `⊥`), quantifiers (`∀`, `∃`), descriptions (`ε`, `ι`), equality (`=`), parentheses, logical axioms (`E1`–`E3`, `Q1`, `Q2`), and inference rules (`QR1`, `QR2`, `PC`/`PC2`).
- **`ZFC` (Zermelo–Fraenkel Set Theory with Choice):** Extends `FOL` with membership (`∈`) and the 9 ZFC axioms/schemas.
- **`PA` (Peano Arithmetic):** Extends `FOL` with constant `0`, successor `S` (`S x`), and Peano axioms `PA1`, `PA2`, and induction schema `PA_ind`. Operations such as `+`, `⋅`, exponentiation, and `≤` can be defined inductively from `S`.

Saved session states and command histories are bound to the formal theory in which they were created.

> **Tip on Typing:** Words made of letters, digits, and underscores (like `x`, `x_1`, `setA`) stay together as single names. Special symbols (like `(`, `)`, `=`) and Unicode math symbols (`∀`, `∃`, `∈`, `α`, `β`) are automatically recognized as separate symbols—you don't even need spaces around parentheses or Greek letters.

### Short Names vs. Long Names & Nicknames
Every object you define has a **single-word nickname** (used to refer to it quickly in commands) and a **mathematical notation** (how it appears inside formulas):
- **Short object:** Its notation is a single word, so its nickname and notation are the same (e.g., `emptyset`).
- **Long object:** Its notation has multiple symbols or arguments (e.g., `"x ⊆ y"` or `"| x |"`), enclosed in double quotes `"..."`, and given a short nickname like `subset` or `abs`.
- **Rule of thumb:** Nicknames must always be unique so commands never get confused. However, two different operations *can* share the same mathematical notation (for example, `|x|` for both absolute value and norm)—see **Operator Precedence & Duplicates** below.

### Natural Variables vs. Assumed Variables
- **Natural Variables** (created with `cv`): Represent completely arbitrary, unconstrained objects. You can introduce a `∀` quantifier over them.
- **Assumed Variables** (introduced automatically when eliminating an existential statement $\exists x\, P(x)$ with `intro`): Represent a specific *witness* whose existence was assumed. Because it is a fixed witness rather than an arbitrary object, the prover prevents you from accidentally generalizing it to "for all $x$".

---

## 2. Defining Your Own Mathematical Language

### Creating Variables & Placeholders
Before defining a general operation like $A \subseteq B$ or $\{x_1, \dots, x_n\}$, you create **placeholders** (dummy slots) to represent arbitrary inputs in your definition:

| Command | Creates | Used For |
| :--- | :--- | :--- |
| `cv v1 v2 ... vn` | Natural variables | Actual variables in formulas |
| `cpv v1 ... vn` | Variable placeholders | Dummy variable slots (e.g., bound variable in a quantifier macro) |
| `cpt t1 ... tn` | Term placeholders | Arbitrary term slots (variables or compound expressions) |
| `cpu u1 ... un` | Non-variable term placeholders | Compound term slots (rejects bare variables) |
| `cpf f1 ... fn` | Formula placeholders | Arbitrary formula slots |
| `cdv`, `cdt`, `cdu`, `cdf` | Distinct placeholders | Slots that take **different** inputs in each repetition instance |
| `cR r <pattern>` | Repetition placeholder | Variadic patterns repeated $0$ or more times (e.g., `, t_i`) |

### Defining Terms, Formulas, Macros & Schemas
Use `def_f` (for functions/terms, returning an object) and `def_r` (for relations/formulas, returning a true/false statement):

```text
def_f <nickname> ["<notation>"] [<definition>]
def_r <nickname> ["<notation>"] [<definition>]
```

Depending on what you include, you get one of four kinds of mathematical objects:
1. **No placeholders, has definition** $\to$ **Term** (`def_f`) or **Formula** (`def_r`).
2. **Has placeholders, has definition** $\to$ **Function Macro** (`def_f`) or **Relation Macro** (`def_r`).
3. **No placeholders, no definition** $\to$ **Term Schema** (`def_f`) or **Formula Schema** (`def_r`).
4. **Has placeholders, no definition** $\to$ **Function Schema** (`def_f`) or **Relation Schema** (`def_r`).

- If you omit `"<notation>"`, it is a **short** object whose notation is just `<nickname>`.
- **Arbitrary notation:** You can place the symbol anywhere—prefix (`f(x, y)`), infix (`x ⊆ y`), or mixfix (`| x |`).
- **Inductive / recursive definitions:** Because the notation is registered before the definition is read, a macro can refer to itself (e.g., inductive Peano addition).
- **Schemas as Theorem Templates:** A proven formula containing a schema (e.g., a generic relation schema $R(x)$) acts as a **theorem schema**. You can later instantiate it for any concrete relation with a similar signature using `is`, without re-proving it!

---

## 3. Operator Precedence & Duplicate Notations

By default, every newly defined notation has priority `0`.
- **Higher priority binds tighter** (just like $\times$ binds tighter than $+$ in arithmetic, so $a + b \times c$ means $a + (b \times c)$).
- **Tie-breaker:** When two operators have the same priority, the prover groups from the **left** (so $6 - 3 - 2$ means $(6 - 3) - 2$).
- **Changing priority:** Use `priority <nickname> <number>` (e.g., `priority mult 2.0`).
- **Duplicate notations (e.g., `|x|` for abs and norm):** If you define a second object with the exact same notation and priority as an existing one, the prover will immediately ask you to enter a different priority number so it can tell them apart.

---

## 4. Proving Theorems

### Direct Axioms & Propositional Logic
- **`ua <formula> <axiom>`** — Proves `<formula>` directly if it matches a logical or ZFC axiom:
  - **Logical axioms:** `E1` ($t = t$), `E2` (term congruence), `E3` (formula congruence), `Q1` ($\forall x\, R(x) \Rightarrow R(t)$), `Q2` ($R(t) \Rightarrow \exists x\, R(x)$)
  - **PA axioms (in `PA` theory):** `PA1` ($\forall x\,\neg(S\,x = 0)$), `PA2` ($\forall x\,\forall y\,(S\,x = S\,y \Rightarrow x = y)$), `PA_ind` ($(\Phi(0) \land \forall x\,(\Phi(x) \Rightarrow \Phi(S\,x))) \Rightarrow \forall x\,\Phi(x)$)
  - **ZFC axioms (in `ZFC` theory):** `extension`, `regularity`, `specification`, `pairing`, `union`, `power`, `infinity`, `replacement`, `choice`
- **`ir <goal> <rule> [<p1> <p2> ...]`** — Proves `<goal>` from already-proven premises `<p1>...` using `QR1` ($\Phi \Rightarrow \Psi(y) \vdash \Phi \Rightarrow \forall x\, \Psi(x)$ for a natural variable $y$ not assumed and not free in $\Phi$ or $\forall x\, \Psi(x)$), `QR2` ($\Psi(y) \Rightarrow \Phi \vdash (\exists x\, \Psi(x)) \Rightarrow \Phi$ under the symmetric condition), `PC` (truth tables), or `PC2` (Gentzen sequent calculus). This includes Modus Ponens and all propositional tautologies. (To generalize a standalone formula directly into $\forall x\, \Psi(x)$, open `mission <goal>` and use `intro`.)
- **`apply <axiom_or_rule> [<p1> ...]`** — Shortcut inside any sub-proof: applies an axiom or inference rule directly to your **current target formula**.
- **`epsilon <exists_f> <new_term> <new_f>`** — From a proven $\exists x\, f(x)$, defines `<new_term>` as $\varepsilon x\, f(x)$ and marks $f(\text{new\_term})$ proven.
- **`iota <unique_exists_f> <new_term> <new_f> <fresh_var> <unique_f>`** — From a proven unique existence $\exists x\, (f(x) \land \forall y\, (f(y) \Rightarrow x = y))$, defines `<new_term>` as $\iota x\, f(x)$ and marks both $f(\text{new\_term})$ and $\forall v_1\, (f(v_1) \Leftrightarrow v_1 = \text{new\_term})$ proven.

### Natural Proof Structuring (Working Like on Paper)
| Command | What It Does |
| :--- | :--- |
| `mission <f>` | Opens a sub-proof with `<f>` as the target to prove. |
| `contra <f> <neg_f> <bot>` | Opens a proof by contradiction: assumes `<neg_f>` ($\neg f$) and sets target `<bot>` ($\bot$). |
| `imply <f1> <f2>` | When target is $f_1 \Rightarrow f_2$, assumes $f_1$ locally and changes target to $f_2$. |
| `split <f1> <f2>` | When target is $f_1 \land f_2$, splits the goal: current target becomes $f_1$ and a new `mission` opens for $f_2$. |
| `iff <f1> <f2>` | When target is $A \Leftrightarrow B$, replaces the current target with `<f1>` ($A \Rightarrow B$) and opens a new `mission` for `<f2>` ($B \Rightarrow A$). |
| `apply <axiom\|rule\|search> [...]` | Directly proves the active sub-proof target using an axiom, inference rule + premises, or `search [time] [space]`. |
| `apply2 <QR1\|QR2> <new_target> [fresh_var]` | Reduces $\Phi \Rightarrow \forall x\, \Psi(x)$ to $\Phi \Rightarrow \Psi(y)$ (`QR1`) or $(\exists x\, \Psi(x)) \Rightarrow \Phi$ to $\Psi(y) \Rightarrow \Phi$ (`QR2`) in-place as `<new_target>`. |
| `apply3 <proven_imp> <new_target>` | Backward Modus Ponens: if `<proven_imp>` is $\Psi \Rightarrow \Phi$ and your current target is $\Phi$, reduces the target to `<new_target>` ($\Psi$). |
| `left <f1>` / `right <f2>` | When target is $f_1 \lor f_2$, narrows the target to proving $f_1$ (or $f_2$). |
| `intro [<f1>] <var_or_term> <f2>` | Instantiates a proven $\forall x\, P(x)$ with a term $t$, introduces an assumed witness for a proven $\exists x\, P(x)$, or strips a quantifier from your current target (omit `<f1>` to act on the current target). |
| `and <f1> <f2> <f3>` | Extracts $f_2$ and $f_3$ from $f_1 = f_2 \land f_3$ (both proven if $f_1$ is proven). |
| `or <f1> <f2> <f3>` | Extracts $f_2$ and $f_3$ from $f_1 = f_2 \lor f_3$ as helper formulas. |
| `neg+ [<f1>] [<f2>]` / `neg- [<f1>] [<f2>]` | Adds or removes double negation ($\neg\neg$). Omit `<f2>` to update in place; omit both to update the current target in place. |
| `df <f1>` | Removes `<f1>`'s proven mark across all workspaces. |
| `do <x>` | Deletes an unreferenced user symbol `<x>` and its owned production rules (fails if dependency count > 0, or on built-ins, assumed variables, or active mission targets/parents). |
| `reorganise` | Compacts deleted slots, clears recycle bins and swap files, and resets undo history (cannot be undone past `reorganise`). |
| `exit` | Closes the current sub-proof without proving its target (or quits if in the main workspace). |

### Automation
- **`auto <f>`** — Automatically tries all axioms, strips outer quantifiers where safe, breaks propositional structure into clauses, and recurses.
- **`search <f> [time_limit_sec] [space_limit]`** (or **`apply search [time_limit_sec] [space_limit]`** inside a sub-proof) — Bounded dovetailing forward graph search (defaults: `5.0`s, `2500` generated structures) that interleaves term/formula generation with axioms, Modus Ponens, biconditionals, `Q1`, `QR1`/`QR2`, and `PC`/`PC2` while respecting level locks.
- **`rr <f> [<seconds>]`** — Automated **Resolution Refutation** *(planned/not yet enabled in CLI)*.
- **`rrp <f> [<seconds>]`** — Resolution Refutation enhanced with **Paramodulation** *(planned/not yet enabled in CLI)*.

### Interactive Games & Curriculum (`Game Mode`)
Choose **Game Mode** at startup to practice interactively across structured campaigns in `games/`:
- **`basics_of_itp`** (22 levels, `FOL`) — Equality (`E1`–`E3`), Propositional Logic (`PC`/`PC2`), Quantifiers (`Q1`/`Q2`/`QR1`/`QR2`), Macros, `epsilon`, and `iota`.
- **`advanced_repl_commands`** (19 levels, `FOL`) — Missions, `contra`, `intro`, `apply2`/`apply3`, `simp_l`/`simp_r`, `split`/`iff`, `is`, `auto`, `search`, and `st`/`cb`/`ca`.
- **`natural_number_game`** (8 levels, `PA`) — `PA1`, `PA2`, induction (`PA_ind`), predecessor dichotomy, inductive addition & multiplication identities, and order comparison.
- **`set_theory`** (15 levels, `ZFC`) — Extension, Subset properties, Specification, Russell's Paradox, Empty Set, Pairing, Singleton, Union identities, Roster sets (`cR`), and Intersection with $\emptyset$.
Type **`hint`** inside any level to reveal atomic single-command hints (with the suggested command highlighted in red); every level markdown file also includes a `## Walkthrough` section for reference.

---

## 5. Rewriting, Expanding & Substituting

Whenever a command accepts an optional occurrence number `[n]`, omitting `n` applies the change at **all** matching locations from left to right.

- **`fold <macro> [n] <in_expr> <new_name>`** (or **`fold <macro> [n] [<new_target>]`** inside a sub-proof) — Expands the $n$-th occurrence of a macro inside `<in_expr>` (or inside your current target formula) into its definition. If the definition contains extra placeholders not in its notation, you will be prompted for nicknames to fill them in. Preserves proven status if no variable capture occurs.
- **`unfold [<macro>] [n] <folded_f> <proven_unfolded_f>`** — Checks that expanding `<folded_f>` matches an already-proven `<proven_unfolded_f>` (automatically guessing extra placeholders, and even `<macro>` or `n` if omitted) and marks `<folded_f>` proven!
- **`is <expr> [n] <schema> <concrete> <new_name>`** — Replaces the $n$-th occurrence of a schema with a concrete term/formula/macro of similar notation. If `<expr>` was proven and no capture occurs, `<new_name>` is also proven.
- **`st <var> <term> [n] <in_expr> <new_name>`** — Substitutes free occurrences of `<var>` with `<term>` (fails if `<var>` is hidden inside an unexpanded macro; warns/withholds proven status if variable capture occurs).
- **`cb <old_var> <new_var> [n] <in_expr> <new_name>`** — Renames bound occurrences of `<old_var>` to `<new_var>`.
- **`ca <old_var> <new_var> [n] <in_expr> <new_name>`** — Renames all occurrences (free or bound) of `<old_var>` to `<new_var>`.
- **`simp_l <eq_or_iff> [n] <in_expr> <new_name>`** / **`simp_r ...`** — Using a proven equality $t_4 = t_5$ or equivalence $f_4 \Leftrightarrow f_5$, replaces left-hand side with right-hand side (`simp_l`) or right-hand side with left-hand side (`simp_r`).
- **`cnf <f1> <f2>`** / **`dnf <f1> <f2>`** — Converts `<f1>` into Prenex Conjunctive or Disjunctive Normal Form saved as `<f2>` (preserving proven status).

---

## 6. Inspecting, Undoing & Saving Your Work

### Visual Inspection
- **`occ <fold|is|st|cb|ca|simp_l|simp_r> ...`** — Inspects and highlights every matching occurrence inline as `[1: ...]`, `[2: ...]`, … along with a numbered list so you can pick the exact `n` index before modifying anything (`occ fold <macro> [src]`, `occ is <src> <schema>`, `occ st|cb|ca <var> <src>`, `occ simp_l|simp_r <eq_or_iff> <src>`).
- **`print <nickname>`** — Draws the full tree structure of a term or formula in 2D, color-coded by height from the leaves.
- **`state`** — Prints every workspace from bottom to top (workspace index in **red**, non-empty categories in **orange**, nicknames in **black**, and expressions color-cycled by bracket depth).
- **`help`** / **`guide`** — Displays all commands with syntaxes and examples.

### Undo, Redo & Memory Management
- **`undo`** / **`redo`** — Step backward or forward through your commands cleanly (including restoring closed sub-proofs or deleted objects).
- **`swap <x>`** / **`restore <x>`** — Moves the oldest `x` deleted items from memory to disk (or restores them back) during very long proof sessions.

### Saving & Loading
- **`save`** / **`show`** / **`load`** — Saves, lists, or reloads your **entire session state** (workspaces, definitions, proofs, and undo/redo history) in `program_states/`. Ask for confirmation before overwriting or loading.
- **`save_h`** / **`show_h`** / **`load_h`** — Saves, lists, or replays the **command history** (from program start or the last `load_h`) in `history_files/`.

---

## 7. Worked Example: Defining Subset ($\subseteq$) and Proving $A \subseteq A$

```text
# 1. Create variable A, variable placeholder x, and term placeholders t1, t2
cv A
cpv x
cpt t1 t2

# 2. Define subset relation macro: "t1 ⊆ t2" means ∀x (x ∈ t1 ⇒ x ∈ t2)
def_r subset "t1 ⊆ t2" ∀x (x ∈ t1 ⇒ x ∈ t2)

# 3. State the reflexivity theorem: A ⊆ A
def_r refl_sub A ⊆ A

# 4. Expand 'subset' inside refl_sub (prompts for bound variable name, e.g. z) -> ∀z (z ∈ A ⇒ z ∈ A)
fold subset refl_sub refl_sub_expanded

# 5. Prove it using a sub-proof and propositional logic
mission refl_sub_expanded
intro y goal_inner          # Goal becomes: y ∈ A ⇒ y ∈ A
apply PC                    # Propositional tautology (P ⇒ P) closes the sub-proof!
```

---

## 8. Tips & Precautions for Smooth Proofs
1. **Expand before substituting hidden variables:** If a variable only appears *inside* the definition of a macro (not visibly in your formula), use `fold` to expand the macro first before calling `st` or `cb`.
2. **Place repetition suffixes at the end:** When writing a macro definition with a `RepetitionPlaceholder` (like `r`), put `r` at the trailing position (e.g., `y = x1 r` where `r` repeats `∨ y = x_i`) rather than before a binary operator.
3. **Avoid double-parenthesizing bare variables in non-variable slots:** If an operation explicitly expects a compound (non-variable) term, pass a compound term rather than wrapping a bare variable in extra parentheses like `f((x))`.
