# Level 5: No Number Equals Its Own Successor

## Theory: PA

## Initial State
```zfcstate
WkZDMQIAAAACBgAAAAAAAAACAAAAAAAAAFBGBQAAAAAAAAABAAAAAAAAAEYEAAAAAAAAAAEAAAAAAAAAVgMAAAAAAAAAAQAAAAAAAABVAgAAAAAAAAABAAAAAAAAAFQBAAAAAAAAAAEAAAAAAAAAUAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAB0AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAAAAAAAAQAAAAAAAAAEAAAAAAAAAAAAAAAAAAIAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAUAAAAAAAAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAwAAAAAAAAAAAAAAAAAEAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAACAAAAAAAAAAAAAAAAAAUAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAAHAAAAAAAAAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAgAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAcAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAkAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAgAAAAAAAAABAAAAAAAAAACAAAAAAAAAAoAAAAAAAAABAAAAAAAAAAAAAAAAAAJAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAAAAAAAAAKAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAsAAAAAAAAABAAAAAAAAAAAAAAAAAALAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA0AAAAAAAAABAAAAAAAAAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA4AAAAAAAAABAAAAAAAAAAAAAAAAAANAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAGAAAAAAAAAAQAAAAAAAAABwAAAAAAAAAAAAAAAAAOAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAPAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAPAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAQAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAASAAAAAAAAAAAAAAAAABEAAAAAAAAABAAAAAAAAAABAAAAAAAAABEAAAAAAAAAAAAAAAAAEgAAAAAAAAAEAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAATAAAAAAAAAAEAAAAAAAAAAAAAAAAAEwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABgAAAAAAAAAFAAAAAAAAAAcAAAAAAAAAAAAAAAAAFAAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAALAAAAAAAAAAUAAAAAAAAAAAAAAAAAFQAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAMAAAAAAAAAAUAAAAAAAAAAAAAAAAAFgAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAANAAAAAAAAAAUAAAAAAAAAAAAAAAAAFwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAOAAAAAAAAAAUAAAAAAAAAAAAAAAAAGAAAAAAAAAAFAAAAAAAAAAIAAAAAAAAACgAAAAAAAAAFAAAAAAAAAAAAAAAAABkAAAAAAAAABQAAAAAAAAABAAAAAAAAABIAAAAAAAAAAAAAAAAAGgAAAAAAAAAFAAAAAAAAAAEAAAAAAAAAEQAAAAAAAAAAAAAAAAAbAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAVAAAAAAAAAAAAAAAAABwAAAAAAAAAAQAAAAAAAAACAAAAAAAAABQAAAAAAAAAAQAAAAAAAAAAAAAAAAAWAAAAAAAAAAAAAAAAAAAAAQAAAAAAAABQFwAAAAAAAAAAAAEAAAAAAAAAAQAAAAAAAABUFwAAAAAAAAAAAAIAAAAAAAAAAQAAAAAAAABVFwAAAAAAAAAAAAMAAAAAAAAAAQAAAAAAAABWFwAAAAAAAAAAAAQAAAAAAAAAAQAAAAAAAABGFwAAAAAAAAAAAAUAAAAAAAAAAgAAAAAAAABQRhcAAAAAAAAAAAAGAAAAAAAAAAEAAAAAAAAAKBYAAAAAAAAAAAAHAAAAAAAAAAEAAAAAAAAAKRYAAAAAAAAAAAAIAAAAAAAAAAIAAAAAAAAAzrUWAAAAAAAAAAAACQAAAAAAAAACAAAAAAAAAM65FgAAAAAAAAAAAAoAAAAAAAAAAgAAAAAAAADCrBYAAAAAAAAAAAALAAAAAAAAAAMAAAAAAAAA4oinFgAAAAAAAAAAAAwAAAAAAAAAAwAAAAAAAADiiKgWAAAAAAAAAAAADQAAAAAAAAADAAAAAAAAAOKHkhYAAAAAAAAAAAAOAAAAAAAAAAMAAAAAAAAA4oeUFgAAAAAAAAAAAA8AAAAAAAAAAwAAAAAAAADiiIAWAAAAAAAAAAAAEAAAAAAAAAADAAAAAAAAAOKIgxYAAAAAAAAAAAARAAAAAAAAAAMAAAAAAAAA4oqlFgAAAAAAAAAAABIAAAAAAAAAAwAAAAAAAADiiqQWAAAAAAAAAAAAEwAAAAAAAAABAAAAAAAAAD0WAAAAAAAAAAAAFAAAAAAAAAABAAAAAAAAAFMWAAAAAAAAAAAAFQAAAAAAAAABAAAAAAAAADAAAAAAAAAAAAAAAQAAAAAAAAAWAAAAAAAAAB0AAAAAAAAA/////////////////////wAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==
```

## Preloaded Environment
```text
Environment 0 (root)
```

## Goal Formulas
- ∀ x ¬ ( x = S x )

## Allowed Commands
- cv, def_r, ua, ir, apply

## Allowed Axioms
- E1, E3, Q1, PA1, PA2, PA_ind

## Allowed Rules
- PC, PC1, PC2, QR1

## Hints
1. The 'add_base' axiom already shows that '∀x x + 0 = x'. In order to show that 0 is the additive identity for natural numbers, we also have to show that '∀x 0 + x = x'. For this we will use the principle of mathematical induction.
2. First, prove the base case which is '0 + 0 = 0' which is straightforward using the 'add_base' axiom.
3. Use 'intro n n_goal' to introduce a fresh variable. This converts the goal into '0 + n = n ⇒ 0 + S n = S n' named 'n_goal'.
4. Then use the 'imply n_hyp' command. This reduces the goal to '0 + S n = S n' and gives you a proven assumption theorem '0 + n = n' named 'n_hyp'.
5. Finally, create the full induction formula '( 0 + 0 = 0 ∧ ∀x ( 0 + x = x ⇒ 0 + S x = S x ) ) ⇒ ∀x 0 + x = x', prove it with 'apply <name> induction', and then use propositional calculus ('PC1') along with your base case, inductive step, and induction theorem to prove the final goal '∀x 0 + x = x'!
6. Declare natural variable(s) with 'cv x y v1 v2'.
7. Define formula/relation macro with 'def_r z0 0 = 0'.
8. Prove using axiom with 'ua z0 E1'.
9. Define formula/relation macro with 'def_r ns0 ¬ ( S 0 = 0 )'.
10. Prove using axiom with 'ua ns0 PA1'.
11. Define formula/relation macro with 'def_r vv1 v1 = v1'.
12. Prove using axiom with 'ua vv1 E1'.
13. Define formula/relation macro with 'def_r e3v v1 = v2 ⇒ ( v1 = v1 ⇒ v2 = v1 )'.
14. Prove using axiom with 'ua e3v E3'.
15. Define formula/relation macro with 'def_r sym_v v1 = v2 ⇒ v2 = v1'.
16. Prove using inference rule with 'ir sym_v PC2 vv1 e3v'.
17. Define formula/relation macro with 'def_r sv_in 0 = 0 ⇒ ( v1 = v2 ⇒ v2 = v1 )'.
18. Prove using inference rule with 'ir sv_in PC2 sym_v'.
19. Define formula/relation macro with 'def_r sv_q2 0 = 0 ⇒ ∀ v2 ( v1 = v2 ⇒ v2 = v1 )'.
20. Prove using inference rule with 'ir sv_q2 QR1 sv_in'.
21. Define formula/relation macro with 'def_r sym2 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )'.
22. Prove using inference rule with 'ir sym2 PC2 z0 sv_q2'.
23. Define formula/relation macro with 'def_r sv_in2 0 = 0 ⇒ ∀ v2 ( v1 = v2 ⇒ v2 = v1 )'.
24. Prove using inference rule with 'ir sv_in2 PC2 sym2'.
25. Define formula/relation macro with 'def_r sv_q1 0 = 0 ⇒ ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )'.
26. Prove using inference rule with 'ir sv_q1 QR1 sv_in2'.
27. Define formula/relation macro with 'def_r sym_all ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )'.
28. Prove using inference rule with 'ir sym_all PC2 z0 sv_q1'.
29. Define formula/relation macro with 'def_r q1_s1 ( ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 ) ) ⇒ ∀ v2 ( 0 = v2 ⇒ v2 = 0 )'.
30. Prove using axiom with 'ua q1_s1 Q1'.
31. Define formula/relation macro with 'def_r s1 ∀ v2 ( 0 = v2 ⇒ v2 = 0 )'.
32. Prove using inference rule with 'ir s1 PC2 sym_all q1_s1'.
33. Define formula/relation macro with 'def_r q1_s2 ( ∀ v2 ( 0 = v2 ⇒ v2 = 0 ) ) ⇒ ( 0 = S 0 ⇒ S 0 = 0 )'.
34. Prove using axiom with 'ua q1_s2 Q1'.
35. Define formula/relation macro with 'def_r s2 0 = S 0 ⇒ S 0 = 0'.
36. Prove using inference rule with 'ir s2 PC2 s1 q1_s2'.
37. Define formula/relation macro with 'def_r base ¬ ( 0 = S 0 )'.
38. Prove using inference rule with 'ir base PC2 ns0 s2'.
39. Define formula/relation macro with 'def_r p2b S x = S S x ⇒ x = S x'.
40. Prove using axiom with 'ua p2b PA2'.
41. Define formula/relation macro with 'def_r step ¬ ( x = S x ) ⇒ ¬ ( S x = S S x )'.
42. Prove using inference rule with 'ir step PC2 p2b'.
43. Define formula/relation macro with 'def_r qr_in 0 = 0 ⇒ ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )'.
44. Prove using inference rule with 'ir qr_in PC2 step'.
45. Define formula/relation macro with 'def_r qr_all 0 = 0 ⇒ ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )'.
46. Prove using inference rule with 'ir qr_all QR1 qr_in'.
47. Define formula/relation macro with 'def_r all_step ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )'.
48. Prove using inference rule with 'ir all_step PC2 z0 qr_all'.
49. Define formula/relation macro with 'def_r ind ( ¬ ( 0 = S 0 ) ∧ ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) ) ) ⇒ ∀ x ¬ ( x = S x )'.
50. Prove using axiom with 'ua ind PA_ind'.
51. Define formula/relation macro with 'def_r goal ∀ x ¬ ( x = S x )'.
52. Prove using inference rule with 'ir goal PC2 base all_step ind'.

## Walkthrough
```itp
cv x y v1 v2
def_r z0 0 = 0
ua z0 E1
def_r ns0 ¬ ( S 0 = 0 )
ua ns0 PA1
def_r vv1 v1 = v1
ua vv1 E1
def_r e3v v1 = v2 ⇒ ( v1 = v1 ⇒ v2 = v1 )
ua e3v E3
def_r sym_v v1 = v2 ⇒ v2 = v1
ir sym_v PC2 vv1 e3v
def_r sv_in 0 = 0 ⇒ ( v1 = v2 ⇒ v2 = v1 )
ir sv_in PC2 sym_v
def_r sv_q2 0 = 0 ⇒ ∀ v2 ( v1 = v2 ⇒ v2 = v1 )
ir sv_q2 QR1 sv_in
def_r sym2 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )
ir sym2 PC2 z0 sv_q2
def_r sv_in2 0 = 0 ⇒ ∀ v2 ( v1 = v2 ⇒ v2 = v1 )
ir sv_in2 PC2 sym2
def_r sv_q1 0 = 0 ⇒ ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )
ir sv_q1 QR1 sv_in2
def_r sym_all ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 )
ir sym_all PC2 z0 sv_q1
def_r q1_s1 ( ∀ v1 ∀ v2 ( v1 = v2 ⇒ v2 = v1 ) ) ⇒ ∀ v2 ( 0 = v2 ⇒ v2 = 0 )
ua q1_s1 Q1
def_r s1 ∀ v2 ( 0 = v2 ⇒ v2 = 0 )
ir s1 PC2 sym_all q1_s1
def_r q1_s2 ( ∀ v2 ( 0 = v2 ⇒ v2 = 0 ) ) ⇒ ( 0 = S 0 ⇒ S 0 = 0 )
ua q1_s2 Q1
def_r s2 0 = S 0 ⇒ S 0 = 0
ir s2 PC2 s1 q1_s2
def_r base ¬ ( 0 = S 0 )
ir base PC2 ns0 s2
def_r p2b S x = S S x ⇒ x = S x
ua p2b PA2
def_r step ¬ ( x = S x ) ⇒ ¬ ( S x = S S x )
ir step PC2 p2b
def_r qr_in 0 = 0 ⇒ ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )
ir qr_in PC2 step
def_r qr_all 0 = 0 ⇒ ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )
ir qr_all QR1 qr_in
def_r all_step ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) )
ir all_step PC2 z0 qr_all
def_r ind ( ¬ ( 0 = S 0 ) ∧ ∀ x ( ¬ ( x = S x ) ⇒ ¬ ( S x = S S x ) ) ) ⇒ ∀ x ¬ ( x = S x )
ua ind PA_ind
def_r goal ∀ x ¬ ( x = S x )
ir goal PC2 base all_step ind
```
