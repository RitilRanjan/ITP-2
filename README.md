# Antigravity ITP — ZFC Interactive Theorem Prover

A holistic Interactive Theorem Prover (ITP) grounded in Zermelo–Fraenkel Set Theory with Choice (ZFC), designed from first principles in C++ with strict **SOLID** architecture and natural mathematical ergonomics for students and educators.

---

## Architecture & Low-Level Design (LLD)

Start with **[docs/design/00_MASTER_HANDOFF.md](docs/design/00_MASTER_HANDOFF.md)** for the complete zero-context architectural summary, CMake target layout, invariants, and phased implementation roadmap.

- **Detailed Design Specs (`docs/design/01`–`10`):** Full class, state, sequence, and data-flow Mermaid diagrams.
- **Conversation History:** Saved in **[docs/CONVERSATION_HISTORY.html](docs/CONVERSATION_HISTORY.html)** (standalone interactive browser view with KaTeX + Mermaid rendering) and **[docs/CONVERSATION_HISTORY.md](docs/CONVERSATION_HISTORY.md)**.
- **v1 Snapshot Archive:** **[docs/design_v1_snapshot/](docs/design_v1_snapshot/SUMMARY_AND_DECISIONS.md)** (archived prior to unifying placeholder AST nodes).

*(Tip: To view `.md` files with Mermaid diagrams inside Antigravity IDE / VS Code, press `Cmd + Shift + V` with the **Markdown Preview Mermaid Support** (`bierner.markdown-mermaid`) extension installed.)*

---

## Documented User Precautions & Rare Edge Cases

1. **Parenthesized Variables in `NonVarTermPlaceholder` (`f((x))`):**
   - Grammar non-terminal `U` rejects bare variables (`V`), while `( T )` belongs to `T`. If a user manually writes `f((x))` where `f` takes a `U` placeholder, avoiding unnecessary double-parenthesizing around bare variables in `U` positions is left to the user.
2. **Placement of `RepetitionPlaceholder` in `Definition` Arguments:**
   - When using a `RepetitionPlaceholder` representing an incomplete/infix fragment (such as `∨ y = x_i`) inside a `Definition`, place it as an **optional trailing suffix** (e.g., `y = x1 RepDef`) rather than at the start or before a binary operator (`RepDef ∨ y = x1`), so removing `RepDef` temporarily during Earley parsing still leaves a valid parseable sentence.
3. **Nonsensical / Gibberish Macro Patterns:**
   - Users are responsible for writing semantically meaningful `RepetitionPlaceholder` patterns inside macro definitions. Soundness of the prover is never affected: nonsensical macro definitions cannot pass `DeductiveSystem` or `ZfcAxiomSystem` rules.
4. **Priority Clashes on Predefined Rules:**
   - The ~30 predefined CFG rules cannot have their priorities modified directly, though recursive clash resolution during `priority t1/f1 x` handles any rare collision automatically.
