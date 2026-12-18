# Level 13: Binary Union is Commutative (A ∪ B = B ∪ A)

## Theory: ZFC

## Initial State
```zfcstate
WkZDMQIAAAABBgAAAAAAAAACAAAAAAAAAFBGBQAAAAAAAAABAAAAAAAAAEYEAAAAAAAAAAEAAAAAAAAAVgMAAAAAAAAAAQAAAAAAAABVAgAAAAAAAAABAAAAAAAAAFQBAAAAAAAAAAEAAAAAAAAAUAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAAAAAAAAQAAAAAAAAAEAAAAAAAAAAAAAAAAAAIAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAUAAAAAAAAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAwAAAAAAAAAAAAAAAAAEAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAACAAAAAAAAAAAAAAAAAAUAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAAHAAAAAAAAAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAgAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAcAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAkAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAgAAAAAAAAABAAAAAAAAAACAAAAAAAAAAoAAAAAAAAABAAAAAAAAAAAAAAAAAAJAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAAAAAAAAAKAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAsAAAAAAAAABAAAAAAAAAAAAAAAAAALAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA0AAAAAAAAABAAAAAAAAAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA4AAAAAAAAABAAAAAAAAAAAAAAAAAANAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAGAAAAAAAAAAQAAAAAAAAABwAAAAAAAAAAAAAAAAAOAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAPAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAPAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAQAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAASAAAAAAAAAAAAAAAAABEAAAAAAAAABAAAAAAAAAABAAAAAAAAABEAAAAAAAAAAAAAAAAAEgAAAAAAAAAEAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAATAAAAAAAAAAEAAAAAAAAAAAAAAAAAEwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABgAAAAAAAAAFAAAAAAAAAAcAAAAAAAAAAAAAAAAAFAAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAALAAAAAAAAAAUAAAAAAAAAAAAAAAAAFQAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAMAAAAAAAAAAUAAAAAAAAAAAAAAAAAFgAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAANAAAAAAAAAAUAAAAAAAAAAAAAAAAAFwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAOAAAAAAAAAAUAAAAAAAAAAAAAAAAAGAAAAAAAAAAFAAAAAAAAAAIAAAAAAAAACgAAAAAAAAAFAAAAAAAAAAAAAAAAABkAAAAAAAAABQAAAAAAAAABAAAAAAAAABIAAAAAAAAAAAAAAAAAGgAAAAAAAAAFAAAAAAAAAAEAAAAAAAAAEQAAAAAAAAAAAAAAAAAbAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAABAAAAAAAAABQAAAAAAAAAAQAAAAAAAAAAAAAAAAAcAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAVAAAAAAAAAAAAAAAAAB0AAAAAAAAAAwAAAAAAAAABAAAAAAAAABYAAAAAAAAAAAAAAAAAHgAAAAAAAAADAAAAAAAAAAEAAAAAAAAAFwAAAAAAAAAAAAAAAAAfAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAYAAAAAAAAAAAAAAAAACAAAAAAAAAAAwAAAAAAAAABAAAAAAAAABkAAAAAAAAAAAAAAAAAIQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAGgAAAAAAAAAAAAAAAAAiAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAbAAAAAAAAAAAAAAAAACMAAAAAAAAAAwAAAAAAAAABAAAAAAAAABwAAAAAAAAAAAAAAAAAJAAAAAAAAAADAAAAAAAAAAEAAAAAAAAAHQAAAAAAAAAAAAAAAAAlAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAeAAAAAAAAAAAAAAAAACYAAAAAAAAAAwAAAAAAAAABAAAAAAAAAB8AAAAAAAAAAAAAAAAAJwAAAAAAAAADAAAAAAAAAAEAAAAAAAAAIAAAAAAAAAAAAAAAAAAoAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAhAAAAAAAAAAAAAAAAACkAAAAAAAAAAQAAAAAAAAABAAAAAAAAACIAAAAAAAAAAAAAAAAAKgAAAAAAAAACAAAAAAAAAAUAAAAAAAAAIwAAAAAAAAABAAAAAAAAACQAAAAAAAAAAQAAAAAAAAAlAAAAAAAAAAAAAAABBQAAAAAAAAD//////////yEAAAAAAAAA//////////8iAAAAAAAAAP//////////ASYAAAAAAAAAKwAAAAAAAAACAAAAAAAAAAIAAAAAAAAAJwAAAAAAAAABAAAAAAAAAAAAAAABAgAAAAAAAAD//////////yEAAAAAAAAAASgAAAAAAAAALAAAAAAAAAACAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAApAAAAAAAAAAEAAAAAAAAAAAAAAAEDAAAAAAAAACEAAAAAAAAA//////////8iAAAAAAAAAAEqAAAAAAAAAC0AAAAAAAAABAAAAAAAAAABAAAAAAAAACsAAAAAAAAAAAAAAAEBAAAAAAAAAP//////////ASsAAAAAAAAALgAAAAAAAAAEAAAAAAAAAAEAAAAAAAAALAAAAAAAAAAAAAAAAQEAAAAAAAAA//////////8BLAAAAAAAAAAvAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAtAAAAAAAAAAAAAAABAQAAAAAAAAD//////////wEtAAAAAAAAAC4AAAAAAAAAAAAAAAAAAAABAAAAAAAAAFAXAAAAAAAAAAAAAQAAAAAAAAABAAAAAAAAAFQXAAAAAAAAAAAAAgAAAAAAAAABAAAAAAAAAFUXAAAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAFYXAAAAAAAAAAAABAAAAAAAAAABAAAAAAAAAEYXAAAAAAAAAAAABQAAAAAAAAACAAAAAAAAAFBGFwAAAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAAoFgAAAAAAAAAAAAcAAAAAAAAAAQAAAAAAAAApFgAAAAAAAAAAAAgAAAAAAAAAAgAAAAAAAADOtRYAAAAAAAAAAAAJAAAAAAAAAAIAAAAAAAAAzrkWAAAAAAAAAAAACgAAAAAAAAACAAAAAAAAAMKsFgAAAAAAAAAAAAsAAAAAAAAAAwAAAAAAAADiiKcWAAAAAAAAAAAADAAAAAAAAAADAAAAAAAAAOKIqBYAAAAAAAAAAAANAAAAAAAAAAMAAAAAAAAA4oeSFgAAAAAAAAAAAA4AAAAAAAAAAwAAAAAAAADih5QWAAAAAAAAAAAADwAAAAAAAAADAAAAAAAAAOKIgBYAAAAAAAAAAAAQAAAAAAAAAAMAAAAAAAAA4oiDFgAAAAAAAAAAABEAAAAAAAAAAwAAAAAAAADiiqUWAAAAAAAAAAAAEgAAAAAAAAADAAAAAAAAAOKKpBYAAAAAAAAAAAATAAAAAAAAAAEAAAAAAAAAPRYAAAAAAAAAAAAUAAAAAAAAAAMAAAAAAAAA4oiIFgAAAAAAAAAAABUAAAAAAAAAAgAAAAAAAAB2MQEAAAAAAAAAAAAWAAAAAAAAAAIAAAAAAAAAdjIBAAAAAAAAAAAAFwAAAAAAAAACAAAAAAAAAHYzAQAAAAAAAAAAABgAAAAAAAAAAQAAAAAAAAB3AQAAAAAAAAAAABkAAAAAAAAAAQAAAAAAAAB1AQAAAAAAAAAAABoAAAAAAAAAAQAAAAAAAAB4AQAAAAAAAAAAABsAAAAAAAAAAQAAAAAAAAB5AQAAAAAAAAAAABwAAAAAAAAAAQAAAAAAAABBAQAAAAAAAAAAAB0AAAAAAAAAAQAAAAAAAABCAQAAAAAAAAAAAB4AAAAAAAAAAwAAAAAAAABwdjELAAAAAAAAAAAAHwAAAAAAAAADAAAAAAAAAHB2MgsAAAAAAAAAAAAgAAAAAAAAAAMAAAAAAAAAcHYzCwAAAAAAAAAAACEAAAAAAAAAAwAAAAAAAABwdDENAAAAAAAAAAAAIgAAAAAAAAADAAAAAAAAAHB0Mg0AAAAAAAAAAAAjAAAAAAAAAAEAAAAAAAAAexYAAAAAAAAAAAAkAAAAAAAAAAEAAAAAAAAALBYAAAAAAAAAAAAlAAAAAAAAAAEAAAAAAAAAfRYAAAAAAAAAAAAmAAAAAAAAAAQAAAAAAAAAcGFpcgMAAAABKgAAAAAAAAAAAAEFAAAAAAAAAAEAAAAAAAAAewMAAAAAAAAAcHQxAQAAAAAAAAAsAwAAAAAAAABwdDIBAAAAAAAAAH0B//////////8GAAAAAAAAAAMAAAAAAAAAAv//////////CAAAAAAAAAAAAAAAAAAAAAH//////////yUAAAAAAAAAAQAAAAAAAAAC//////////8eAAAAAAAAAAEAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAQAAAAAAAAAB//////////8mAAAAAAAAAAEAAAAAAAAAAv//////////HwAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////DAAAAAAAAAADAAAAAAAAAAH//////////xsAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JgAAAAAAAAABAAAAAAAAAAL//////////x8AAAAAAAAAAQAAAAAAAAAC//////////8UAAAAAAAAAAEAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////yUAAAAAAAAAAQAAAAAAAAAC//////////8eAAAAAAAAAAEAAAAAAAAAAv//////////DgAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////CQAAAAAAAAADAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JgAAAAAAAAABAAAAAAAAAAL//////////x8AAAAAAAAAAQAAAAAAAAAC//////////8TAAAAAAAAAAEAAAAAAAAAAf//////////KAAAAAAAAAABAAAAAAAAAAL//////////yEAAAAAAAAAAQAAAAAAAAAC//////////8MAAAAAAAAAAEAAAAAAAAAAf//////////EgAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8mAAAAAAAAAAEAAAAAAAAAAv//////////HwAAAAAAAAABAAAAAAAAAAL//////////xMAAAAAAAAAAQAAAAAAAAAB//////////8pAAAAAAAAAAEAAAAAAAAAAv//////////IgAAAAAAAAABAAAAAAAAAAL//////////wcAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAJwAAAAAAAAADAAAAAAAAAOKLgxYAAAAAAAAAAAAoAAAAAAAAAAMAAAAAAAAAdW5pAwAAAAErAAAAAAAAAAAAAQIAAAAAAAAAAwAAAAAAAADii4MDAAAAAAAAAHB0MQH//////////wYAAAAAAAAAAwAAAAAAAAAC//////////8IAAAAAAAAAAAAAAAAAAAAAf//////////JQAAAAAAAAABAAAAAAAAAAL//////////x4AAAAAAAAAAQAAAAAAAAAB//////////8OAAAAAAAAAAMAAAAAAAAAAv//////////DwAAAAAAAAABAAAAAAAAAAH//////////yYAAAAAAAAAAQAAAAAAAAAC//////////8fAAAAAAAAAAEAAAAAAAAAAf//////////DQAAAAAAAAADAAAAAAAAAAL//////////wYAAAAAAAAAAQAAAAAAAAAB//////////8MAAAAAAAAAAMAAAAAAAAAAf//////////GwAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8mAAAAAAAAAAEAAAAAAAAAAv//////////HwAAAAAAAAABAAAAAAAAAAL//////////xQAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JQAAAAAAAAABAAAAAAAAAAL//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8OAAAAAAAAAAEAAAAAAAAAAf//////////DwAAAAAAAAADAAAAAAAAAAL//////////xAAAAAAAAAAAQAAAAAAAAAB//////////8nAAAAAAAAAAEAAAAAAAAAAv//////////IAAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////CgAAAAAAAAADAAAAAAAAAAH//////////xsAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JgAAAAAAAAABAAAAAAAAAAL//////////x8AAAAAAAAAAQAAAAAAAAAC//////////8UAAAAAAAAAAEAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////ycAAAAAAAAAAQAAAAAAAAAC//////////8gAAAAAAAAAAEAAAAAAAAAAv//////////CwAAAAAAAAABAAAAAAAAAAH//////////xsAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JwAAAAAAAAABAAAAAAAAAAL//////////yAAAAAAAAAAAQAAAAAAAAAC//////////8UAAAAAAAAAAEAAAAAAAAAAf//////////KAAAAAAAAAABAAAAAAAAAAL//////////yEAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACkAAAAAAAAAAwAAAAAAAADiiKoWAAAAAAAAAAAAKgAAAAAAAAAGAAAAAAAAAGJ1bmlvbgMAAAABLAAAAAAAAAAAAAEDAAAAAAAAAAMAAAAAAAAAcHQxAwAAAAAAAADiiKoDAAAAAAAAAHB0MgH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8rAAAAAAAAAAIAAAAAAAAAAv//////////JwAAAAAAAAAAAAAAAAAAAAEhAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAB//////////8qAAAAAAAAAAUAAAAAAAAAAv//////////IwAAAAAAAAABAAAAAAAAAAEhAAAAAAAAACgAAAAAAAAAAQAAAAAAAAAC//////////8hAAAAAAAAAAEAAAAAAAAAAv//////////JAAAAAAAAAABAAAAAAAAAAEiAAAAAAAAACkAAAAAAAAAAQAAAAAAAAAC//////////8iAAAAAAAAAAEAAAAAAAAAAv//////////JQAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACsAAAAAAAAACQAAAAAAAAB0aG1fdW5pb24IAAAAAS0AAAAAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAAAAAAAAAAAB//////////8hAAAAAAAAAAEAAAAAAAAAAv//////////GgAAAAAAAAABAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAEAAAAAAAAAAf//////////HwAAAAAAAAABAAAAAAAAAAL//////////xgAAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////wwAAAAAAAAAAwAAAAAAAAAB//////////8bAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////x8AAAAAAAAAAQAAAAAAAAAC//////////8YAAAAAAAAAAEAAAAAAAAAAv//////////FAAAAAAAAAABAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8rAAAAAAAAAAIAAAAAAAAAAv//////////JwAAAAAAAAABAAAAAAAAAAEhAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8hAAAAAAAAAAEAAAAAAAAAAv//////////GgAAAAAAAAABAAAAAAAAAAL//////////w4AAAAAAAAAAQAAAAAAAAAB//////////8PAAAAAAAAAAMAAAAAAAAAAv//////////EAAAAAAAAAABAAAAAAAAAAH//////////yAAAAAAAAAAAQAAAAAAAAAC//////////8ZAAAAAAAAAAEAAAAAAAAAAf//////////DQAAAAAAAAADAAAAAAAAAAL//////////wYAAAAAAAAAAQAAAAAAAAAB//////////8KAAAAAAAAAAMAAAAAAAAAAf//////////GwAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAL//////////xQAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////IAAAAAAAAAABAAAAAAAAAAL//////////xkAAAAAAAAAAQAAAAAAAAAC//////////8LAAAAAAAAAAEAAAAAAAAAAf//////////GwAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8gAAAAAAAAAAEAAAAAAAAAAv//////////GQAAAAAAAAABAAAAAAAAAAL//////////xQAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////IQAAAAAAAAABAAAAAAAAAAL//////////xoAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAMAAAAAAAAAGgAAAAAAAAAYAAAAAAAAABkAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACwAAAAAAAAACQAAAAAAAABwYWlyX2NvbW0IAAAAAS4AAAAAAAAAAAAAAf//////////EgAAAAAAAAADAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8qAAAAAAAAAAUAAAAAAAAAAv//////////IwAAAAAAAAAAAAAAAAAAAAEhAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8jAAAAAAAAAAEAAAAAAAAAAv//////////HAAAAAAAAAABAAAAAAAAAAL//////////yQAAAAAAAAAAQAAAAAAAAABIgAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////JAAAAAAAAAABAAAAAAAAAAL//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8lAAAAAAAAAAEAAAAAAAAAAv//////////EwAAAAAAAAABAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8qAAAAAAAAAAUAAAAAAAAAAv//////////IwAAAAAAAAABAAAAAAAAAAEhAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8kAAAAAAAAAAEAAAAAAAAAAv//////////HQAAAAAAAAABAAAAAAAAAAL//////////yQAAAAAAAAAAQAAAAAAAAABIgAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////IwAAAAAAAAABAAAAAAAAAAL//////////xwAAAAAAAAAAQAAAAAAAAAC//////////8lAAAAAAAAAAEAAAAAAAAAAQIAAAAAAAAAHAAAAAAAAAAdAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAC0AAAAAAAAADQAAAAAAAABwYWlyX2NvbW1fc3ltCAAAAAEvAAAAAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8EAAAAAAAAAAEAAAAAAAAAAf//////////KgAAAAAAAAAFAAAAAAAAAAL//////////yMAAAAAAAAAAAAAAAAAAAABIQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////JAAAAAAAAAABAAAAAAAAAAL//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8kAAAAAAAAAAEAAAAAAAAAASIAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////yMAAAAAAAAAAQAAAAAAAAAC//////////8cAAAAAAAAAAEAAAAAAAAAAv//////////JQAAAAAAAAABAAAAAAAAAAL//////////xMAAAAAAAAAAQAAAAAAAAAB//////////8EAAAAAAAAAAEAAAAAAAAAAf//////////KgAAAAAAAAAFAAAAAAAAAAL//////////yMAAAAAAAAAAQAAAAAAAAABIQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////IwAAAAAAAAABAAAAAAAAAAL//////////xwAAAAAAAAAAQAAAAAAAAAC//////////8kAAAAAAAAAAEAAAAAAAAAASIAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////yQAAAAAAAAAAQAAAAAAAAAC//////////8dAAAAAAAAAAEAAAAAAAAAAv//////////JQAAAAAAAAABAAAAAAAAAAECAAAAAAAAAB0AAAAAAAAAHAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAAAAAAAABUAAAAAAAAAHAAAAAAAAAD/////////////////////AwAAAAAAAAArAAAAAAAAACwAAAAAAAAALQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
```

## Preloaded Environment
```text
Environment 0 (root)
  Natural Variables
    v1
    v2
    v3
    w
    u
    x
    y
    A
    B
  Variable Placeholders
    pv1
    pv2
    pv3
  Term Placeholders
    pt1
    pt2
  Long Function Macros
    pair "{ pt1 , pt2 }" := ε pv1 ∀ pv2 ( pv2 ∈ pv1 ⇔ ( pv2 = pt1 ∨ pv2 = pt2 ) )
    uni "⋃ pt1" := ε pv1 ∀ pv2 ( pv2 ∈ pv1 ⇔ ∃ pv3 ( pv2 ∈ pv3 ∧ pv3 ∈ pt1 ) )
    bunion "pt1 ∪ pt2" := ⋃ { pt1 , pt2 }
  Short Formulas
    thm_union := ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) )
    pair_comm := { A , B } = { B , A }
    pair_comm_sym := { B , A } = { A , B }
  Proven Formulas
    thm_union
    pair_comm
    pair_comm_sym
```

## Goal Formulas
- A ∪ B = B ∪ A

## Allowed Commands
- cv, def_r, ua, ir, apply, mission, fold, intro, exit

## Allowed Axioms
- E1, E3, Q1, Q2, extension

## Allowed Rules
- QR1, QR2, PC, PC1, PC2

## Hints
1. State the formula or relation macro with 'def_r lem1 ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A )'.
2. Open a proof mission with 'mission lem1'.
3. Introduce or instantiate the quantifier with 'intro z g2'.
4. Expand the macro definition with 'fold bunion'.
5. State the formula or relation macro with 'def_r q1_uab ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )'.
6. State the formula or relation macro with 'def_r uab_all ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )'.
7. Introduce or instantiate the quantifier with 'intro uab_all z uab'.
8. State the formula or relation macro with 'def_r q1_uba ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )'.
9. State the formula or relation macro with 'def_r uba_all ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )'.
10. Introduce or instantiate the quantifier with 'intro uba_all z uba'.
11. State the formula or relation macro with 'def_r eu u = u'.
12. State the formula or relation macro with 'def_r e3vv ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 )'.
13. State the formula or relation macro with 'def_r imp_2 u = u ⇒ ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
14. State the formula or relation macro with 'def_r imp_2q u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
15. State the formula or relation macro with 'def_r e3vv2 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
16. State the formula or relation macro with 'def_r imp_1 u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
17. State the formula or relation macro with 'def_r imp_1q u = u ⇒ ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
18. State the formula or relation macro with 'def_r e3vv1 ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
19. State the formula or relation macro with 'def_r q1_ab1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )'.
20. State the formula or relation macro with 'def_r e3_ab1 ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )'.
21. State the formula or relation macro with 'def_r q1_ab2 ( ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } ) )'.
22. State the formula or relation macro with 'def_r e3a ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } )'.
23. State the formula or relation macro with 'def_r q2a ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )'.
24. State the formula or relation macro with 'def_r fwd ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )'.
25. State the formula or relation macro with 'def_r fwd_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , B } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )'.
26. State the formula or relation macro with 'def_r q2c ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )'.
27. State the formula or relation macro with 'def_r q1_ba1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )'.
28. State the formula or relation macro with 'def_r e3_ba1 ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )'.
29. State the formula or relation macro with 'def_r q1_ba2 ( ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } ) )'.
30. State the formula or relation macro with 'def_r e3d ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } )'.
31. State the formula or relation macro with 'def_r bwd2 ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )'.
32. State the formula or relation macro with 'def_r same_bwd ( ∃ u ( z ∈ u ∧ u ∈ { B , A } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )'.
33. State the formula or relation macro with 'def_r ext_all ∀ v1 ∀ v2 ( ( ∀ x ( x ∈ v1 ⇔ x ∈ v2 ) ) ⇒ v1 = v2 )'.
34. State the formula or relation macro with 'def_r q1a ( ∀ v1 ∀ v2 ( ( ∀ x ( x ∈ v1 ⇔ x ∈ v2 ) ) ⇒ v1 = v2 ) ) ⇒ ∀ v2 ( ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ v2 ) ) ⇒ A ∪ B = v2 )'.
35. State the formula or relation macro with 'def_r ext_1 ∀ v2 ( ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ v2 ) ) ⇒ A ∪ B = v2 )'.
36. State the formula or relation macro with 'def_r q1b ( ∀ v2 ( ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ v2 ) ) ⇒ A ∪ B = v2 ) ) ⇒ ( ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A ) ) ⇒ A ∪ B = B ∪ A )'.
37. State the formula or relation macro with 'def_r ext ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A ) ) ⇒ A ∪ B = B ∪ A'.
38. State the formula or relation macro with 'def_r goal A ∪ B = B ∪ A'.
39. Define formula/relation macro with 'def_r lem1 ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A )'.
40. Open a sub-proof mission with 'mission lem1'.
41. Strip quantifier / introduce witness with 'intro z g2'.
42. Expand/fold definition with 'fold bunion'.
43. Define formula/relation macro with 'def_r q1_uab ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )'.
44. Prove using axiom with 'ua q1_uab Q1'.
45. Define formula/relation macro with 'def_r uab_all ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )'.
46. Prove using inference rule with 'ir uab_all PC2 thm_union q1_uab'.
47. Strip quantifier / introduce witness with 'intro uab_all z uab'.
48. Define formula/relation macro with 'def_r q1_uba ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )'.
49. Prove using axiom with 'ua q1_uba Q1'.
50. Define formula/relation macro with 'def_r uba_all ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )'.
51. Prove using inference rule with 'ir uba_all PC2 thm_union q1_uba'.
52. Strip quantifier / introduce witness with 'intro uba_all z uba'.
53. Define formula/relation macro with 'def_r eu u = u'.
54. Prove using axiom with 'ua eu E1'.
55. Define formula/relation macro with 'def_r e3vv ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 )'.
56. Prove using axiom with 'ua e3vv E3'.
57. Define formula/relation macro with 'def_r imp_2 u = u ⇒ ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
58. Prove using inference rule with 'ir imp_2 PC2 e3vv'.
59. Define formula/relation macro with 'def_r imp_2q u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
60. Prove using inference rule with 'ir imp_2q QR1 imp_2'.
61. Define formula/relation macro with 'def_r e3vv2 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
62. Prove using inference rule with 'ir e3vv2 PC2 eu imp_2q'.
63. Define formula/relation macro with 'def_r imp_1 u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
64. Prove using inference rule with 'ir imp_1 PC2 e3vv2'.
65. Define formula/relation macro with 'def_r imp_1q u = u ⇒ ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
66. Prove using inference rule with 'ir imp_1q QR1 imp_1'.
67. Define formula/relation macro with 'def_r e3vv1 ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )'.
68. Prove using inference rule with 'ir e3vv1 PC2 eu imp_1q'.
69. Define formula/relation macro with 'def_r q1_ab1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )'.
70. Prove using axiom with 'ua q1_ab1 Q1'.
71. Define formula/relation macro with 'def_r e3_ab1 ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )'.
72. Prove using inference rule with 'ir e3_ab1 PC2 e3vv1 q1_ab1'.
73. Define formula/relation macro with 'def_r q1_ab2 ( ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } ) )'.
74. Prove using axiom with 'ua q1_ab2 Q1'.
75. Define formula/relation macro with 'def_r e3a ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } )'.
76. Prove using inference rule with 'ir e3a PC2 e3_ab1 q1_ab2'.
77. Define formula/relation macro with 'def_r q2a ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )'.
78. Prove using axiom with 'ua q2a Q2'.
79. Define formula/relation macro with 'def_r fwd ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )'.
80. Prove using inference rule with 'ir fwd PC2 eu pair_comm e3a q2a'.
81. Define formula/relation macro with 'def_r fwd_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , B } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )'.
82. Prove using inference rule with 'ir fwd_ex QR2 fwd'.
83. Define formula/relation macro with 'def_r q2c ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )'.
84. Prove using axiom with 'ua q2c Q2'.
85. Define formula/relation macro with 'def_r q1_ba1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )'.
86. Prove using axiom with 'ua q1_ba1 Q1'.
87. Define formula/relation macro with 'def_r e3_ba1 ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )'.
88. Prove using inference rule with 'ir e3_ba1 PC2 e3vv1 q1_ba1'.
89. Define formula/relation macro with 'def_r q1_ba2 ( ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } ) )'.
90. Prove using axiom with 'ua q1_ba2 Q1'.
91. Define formula/relation macro with 'def_r e3d ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } )'.
92. Prove using inference rule with 'ir e3d PC2 e3_ba1 q1_ba2'.
93. Define formula/relation macro with 'def_r bwd2 ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )'.
94. Prove using inference rule with 'ir bwd2 PC2 eu pair_comm_sym e3d q2c'.
95. Define formula/relation macro with 'def_r same_bwd ( ∃ u ( z ∈ u ∧ u ∈ { B , A } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )'.
96. Prove using inference rule with 'ir same_bwd QR2 bwd2'.
97. Prove the active mission target with 'apply PC2 uab uba fwd_ex same_bwd'.
98. Define formula/relation macro with 'def_r ext ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A ) ) ⇒ A ∪ B = B ∪ A'.
99. Prove using axiom with 'ua ext extension'.
100. Define formula/relation macro with 'def_r goal A ∪ B = B ∪ A'.
101. Prove using inference rule with 'ir goal PC2 lem1 ext'.

## Walkthrough
```itp
def_r lem1 ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A )
mission lem1
intro z g2
fold bunion
def_r q1_uab ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )
ua q1_uab Q1
def_r uab_all ∀ w ( w ∈ ⋃ { A , B } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , B } ) )
ir uab_all PC2 thm_union q1_uab
intro uab_all z uab
def_r q1_uba ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )
ua q1_uba Q1
def_r uba_all ∀ w ( w ∈ ⋃ { B , A } ⇔ ∃ u ( w ∈ u ∧ u ∈ { B , A } ) )
ir uba_all PC2 thm_union q1_uba
intro uba_all z uba
def_r eu u = u
ua eu E1
def_r e3vv ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 )
ua e3vv E3
def_r imp_2 u = u ⇒ ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )
ir imp_2 PC2 e3vv
def_r imp_2q u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )
ir imp_2q QR1 imp_2
def_r e3vv2 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )
ir e3vv2 PC2 eu imp_2q
def_r imp_1 u = u ⇒ ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )
ir imp_1 PC2 e3vv2
def_r imp_1q u = u ⇒ ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )
ir imp_1q QR1 imp_1
def_r e3vv1 ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) )
ir e3vv1 PC2 eu imp_1q
def_r q1_ab1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )
ua q1_ab1 Q1
def_r e3_ab1 ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) )
ir e3_ab1 PC2 e3vv1 q1_ab1
def_r q1_ab2 ( ∀ v2 ( ( u = u ∧ { A , B } = v2 ) ⇒ ( u ∈ { A , B } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } ) )
ua q1_ab2 Q1
def_r e3a ( u = u ∧ { A , B } = { B , A } ) ⇒ ( u ∈ { A , B } ⇒ u ∈ { B , A } )
ir e3a PC2 e3_ab1 q1_ab2
def_r q2a ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )
ua q2a Q2
def_r fwd ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )
ir fwd PC2 eu pair_comm e3a q2a
def_r fwd_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , B } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { B , A } )
ir fwd_ex QR2 fwd
def_r q2c ( z ∈ u ∧ u ∈ { A , B } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )
ua q2c Q2
def_r q1_ba1 ( ∀ v1 ∀ v2 ( ( u = u ∧ v1 = v2 ) ⇒ ( u ∈ v1 ⇒ u ∈ v2 ) ) ) ⇒ ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )
ua q1_ba1 Q1
def_r e3_ba1 ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) )
ir e3_ba1 PC2 e3vv1 q1_ba1
def_r q1_ba2 ( ∀ v2 ( ( u = u ∧ { B , A } = v2 ) ⇒ ( u ∈ { B , A } ⇒ u ∈ v2 ) ) ) ⇒ ( ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } ) )
ua q1_ba2 Q1
def_r e3d ( u = u ∧ { B , A } = { A , B } ) ⇒ ( u ∈ { B , A } ⇒ u ∈ { A , B } )
ir e3d PC2 e3_ba1 q1_ba2
def_r bwd2 ( z ∈ u ∧ u ∈ { B , A } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )
ir bwd2 PC2 eu pair_comm_sym e3d q2c
def_r same_bwd ( ∃ u ( z ∈ u ∧ u ∈ { B , A } ) ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , B } )
ir same_bwd QR2 bwd2
apply PC2 uab uba fwd_ex same_bwd
def_r ext ( ∀ x ( x ∈ A ∪ B ⇔ x ∈ B ∪ A ) ) ⇒ A ∪ B = B ∪ A
ua ext extension
def_r goal A ∪ B = B ∪ A
ir goal PC2 lem1 ext
```
