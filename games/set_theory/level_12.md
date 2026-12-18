# Level 12: Binary Union Identity (A ∪ ∅ = A)

## Theory: ZFC

## Initial State
```zfcstate
WkZDMQIAAAABBgAAAAAAAAACAAAAAAAAAFBGBQAAAAAAAAABAAAAAAAAAEYEAAAAAAAAAAEAAAAAAAAAVgMAAAAAAAAAAQAAAAAAAABVAgAAAAAAAAABAAAAAAAAAFQBAAAAAAAAAAEAAAAAAAAAUAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAAAAAAAAQAAAAAAAAAEAAAAAAAAAAAAAAAAAAIAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAUAAAAAAAAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAwAAAAAAAAAAAAAAAAAEAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAACAAAAAAAAAAAAAAAAAAUAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAAHAAAAAAAAAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAgAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAcAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAkAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAgAAAAAAAAABAAAAAAAAAACAAAAAAAAAAoAAAAAAAAABAAAAAAAAAAAAAAAAAAJAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAAAAAAAAAKAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAsAAAAAAAAABAAAAAAAAAAAAAAAAAALAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA0AAAAAAAAABAAAAAAAAAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA4AAAAAAAAABAAAAAAAAAAAAAAAAAANAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAGAAAAAAAAAAQAAAAAAAAABwAAAAAAAAAAAAAAAAAOAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAPAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAPAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAQAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAASAAAAAAAAAAAAAAAAABEAAAAAAAAABAAAAAAAAAABAAAAAAAAABEAAAAAAAAAAAAAAAAAEgAAAAAAAAAEAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAATAAAAAAAAAAEAAAAAAAAAAAAAAAAAEwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABgAAAAAAAAAFAAAAAAAAAAcAAAAAAAAAAAAAAAAAFAAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAALAAAAAAAAAAUAAAAAAAAAAAAAAAAAFQAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAMAAAAAAAAAAUAAAAAAAAAAAAAAAAAFgAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAANAAAAAAAAAAUAAAAAAAAAAAAAAAAAFwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAOAAAAAAAAAAUAAAAAAAAAAAAAAAAAGAAAAAAAAAAFAAAAAAAAAAIAAAAAAAAACgAAAAAAAAAFAAAAAAAAAAAAAAAAABkAAAAAAAAABQAAAAAAAAABAAAAAAAAABIAAAAAAAAAAAAAAAAAGgAAAAAAAAAFAAAAAAAAAAEAAAAAAAAAEQAAAAAAAAAAAAAAAAAbAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAABAAAAAAAAABQAAAAAAAAAAQAAAAAAAAAAAAAAAAAcAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAVAAAAAAAAAAAAAAAAAB0AAAAAAAAAAwAAAAAAAAABAAAAAAAAABYAAAAAAAAAAAAAAAAAHgAAAAAAAAADAAAAAAAAAAEAAAAAAAAAFwAAAAAAAAAAAAAAAAAfAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAYAAAAAAAAAAAAAAAAACAAAAAAAAAAAwAAAAAAAAABAAAAAAAAABkAAAAAAAAAAAAAAAAAIQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAGgAAAAAAAAAAAAAAAAAiAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAbAAAAAAAAAAAAAAAAACMAAAAAAAAAAwAAAAAAAAABAAAAAAAAABwAAAAAAAAAAAAAAAAAJAAAAAAAAAADAAAAAAAAAAEAAAAAAAAAHQAAAAAAAAAAAAAAAAAlAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAeAAAAAAAAAAAAAAAAACYAAAAAAAAAAwAAAAAAAAABAAAAAAAAAB8AAAAAAAAAAAAAAAAAJwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAIAAAAAAAAAAAAAAAAAAoAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAhAAAAAAAAAAAAAAAAACkAAAAAAAAABAAAAAAAAAADAAAAAAAAAAEAAAAAAAAAIgAAAAAAAAABAAAAAAAAAAAAAAABAwAAAAAAAAAgAAAAAAAAAP//////////IQAAAAAAAAABIwAAAAAAAAAqAAAAAAAAAAIAAAAAAAAAAQAAAAAAAAAkAAAAAAAAAAAAAAABAQAAAAAAAAD//////////wElAAAAAAAAACsAAAAAAAAAAgAAAAAAAAAFAAAAAAAAACYAAAAAAAAAAQAAAAAAAAAnAAAAAAAAAAEAAAAAAAAAKAAAAAAAAAAAAAAAAQUAAAAAAAAA//////////8gAAAAAAAAAP//////////IQAAAAAAAAD//////////wEpAAAAAAAAACwAAAAAAAAAAgAAAAAAAAACAAAAAAAAACoAAAAAAAAAAQAAAAAAAAAAAAAAAQIAAAAAAAAA//////////8gAAAAAAAAAAErAAAAAAAAAC0AAAAAAAAABAAAAAAAAAABAAAAAAAAACwAAAAAAAAAAAAAAAEBAAAAAAAAAP//////////ASwAAAAAAAAALgAAAAAAAAAEAAAAAAAAAAEAAAAAAAAALQAAAAAAAAAAAAAAAQEAAAAAAAAA//////////8BLQAAAAAAAAAvAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAuAAAAAAAAAAAAAAABAQAAAAAAAAD//////////wEuAAAAAAAAAC8AAAAAAAAAAAAAAAAAAAABAAAAAAAAAFAXAAAAAAAAAAAAAQAAAAAAAAABAAAAAAAAAFQXAAAAAAAAAAAAAgAAAAAAAAABAAAAAAAAAFUXAAAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAFYXAAAAAAAAAAAABAAAAAAAAAABAAAAAAAAAEYXAAAAAAAAAAAABQAAAAAAAAACAAAAAAAAAFBGFwAAAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAAoFgAAAAAAAAAAAAcAAAAAAAAAAQAAAAAAAAApFgAAAAAAAAAAAAgAAAAAAAAAAgAAAAAAAADOtRYAAAAAAAAAAAAJAAAAAAAAAAIAAAAAAAAAzrkWAAAAAAAAAAAACgAAAAAAAAACAAAAAAAAAMKsFgAAAAAAAAAAAAsAAAAAAAAAAwAAAAAAAADiiKcWAAAAAAAAAAAADAAAAAAAAAADAAAAAAAAAOKIqBYAAAAAAAAAAAANAAAAAAAAAAMAAAAAAAAA4oeSFgAAAAAAAAAAAA4AAAAAAAAAAwAAAAAAAADih5QWAAAAAAAAAAAADwAAAAAAAAADAAAAAAAAAOKIgBYAAAAAAAAAAAAQAAAAAAAAAAMAAAAAAAAA4oiDFgAAAAAAAAAAABEAAAAAAAAAAwAAAAAAAADiiqUWAAAAAAAAAAAAEgAAAAAAAAADAAAAAAAAAOKKpBYAAAAAAAAAAAATAAAAAAAAAAEAAAAAAAAAPRYAAAAAAAAAAAAUAAAAAAAAAAMAAAAAAAAA4oiIFgAAAAAAAAAAABUAAAAAAAAAAgAAAAAAAAB2MQEAAAAAAAAAAAAWAAAAAAAAAAIAAAAAAAAAdjIBAAAAAAAAAAAAFwAAAAAAAAACAAAAAAAAAHYzAQAAAAAAAAAAABgAAAAAAAAAAQAAAAAAAAB3AQAAAAAAAAAAABkAAAAAAAAAAQAAAAAAAAB1AQAAAAAAAAAAABoAAAAAAAAAAQAAAAAAAAB4AQAAAAAAAAAAABsAAAAAAAAAAQAAAAAAAAB5AQAAAAAAAAAAABwAAAAAAAAAAQAAAAAAAABBAQAAAAAAAAAAAB0AAAAAAAAAAwAAAAAAAABwdjELAAAAAAAAAAAAHgAAAAAAAAADAAAAAAAAAHB2MgsAAAAAAAAAAAAfAAAAAAAAAAMAAAAAAAAAcHYzCwAAAAAAAAAAACAAAAAAAAAAAwAAAAAAAABwdDENAAAAAAAAAAAAIQAAAAAAAAADAAAAAAAAAHB0Mg0AAAAAAAAAAAAiAAAAAAAAAAMAAAAAAAAA4oiJFgAAAAAAAAAAACMAAAAAAAAABQAAAAAAAABub3RpbgcAAAABKQAAAAAAAAAAAAEDAAAAAAAAAAMAAAAAAAAAcHQxAwAAAAAAAADiiIkDAAAAAAAAAHB0MgH//////////wgAAAAAAAAAAgAAAAAAAAAC//////////8KAAAAAAAAAAAAAAAAAAAAAf//////////DQAAAAAAAAADAAAAAAAAAAL//////////wYAAAAAAAAAAQAAAAAAAAAB//////////8bAAAAAAAAAAMAAAAAAAAAAf//////////JwAAAAAAAAABAAAAAAAAAAL//////////yAAAAAAAAAAAQAAAAAAAAAC//////////8UAAAAAAAAAAEAAAAAAAAAAf//////////KAAAAAAAAAABAAAAAAAAAAL//////////yEAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAJAAAAAAAAAADAAAAAAAAAOKIhRYAAAAAAAAAAAAlAAAAAAAAAAkAAAAAAAAAZW1wdHlfc2V0BAAAAAEqAAAAAAAAAAAAAQEAAAAAAAAAAwAAAAAAAADiiIUB//////////8GAAAAAAAAAAMAAAAAAAAAAv//////////CAAAAAAAAAAAAAAAAAAAAAH//////////yQAAAAAAAAAAQAAAAAAAAAC//////////8dAAAAAAAAAAEAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAQAAAAAAAAAB//////////8lAAAAAAAAAAEAAAAAAAAAAv//////////HgAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////KQAAAAAAAAADAAAAAAAAAAEgAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8lAAAAAAAAAAEAAAAAAAAAAv//////////HgAAAAAAAAABAAAAAAAAAAL//////////yIAAAAAAAAAAQAAAAAAAAABIQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////JAAAAAAAAAABAAAAAAAAAAL//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAJgAAAAAAAAABAAAAAAAAAHsWAAAAAAAAAAAAJwAAAAAAAAABAAAAAAAAACwWAAAAAAAAAAAAKAAAAAAAAAABAAAAAAAAAH0WAAAAAAAAAAAAKQAAAAAAAAAEAAAAAAAAAHBhaXIDAAAAASsAAAAAAAAAAAABBQAAAAAAAAABAAAAAAAAAHsDAAAAAAAAAHB0MQEAAAAAAAAALAMAAAAAAAAAcHQyAQAAAAAAAAB9Af//////////BgAAAAAAAAADAAAAAAAAAAL//////////wgAAAAAAAAAAAAAAAAAAAAB//////////8kAAAAAAAAAAEAAAAAAAAAAv//////////HQAAAAAAAAABAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAEAAAAAAAAAAf//////////JQAAAAAAAAABAAAAAAAAAAL//////////x4AAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////wwAAAAAAAAAAwAAAAAAAAAB//////////8bAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////yUAAAAAAAAAAQAAAAAAAAAC//////////8eAAAAAAAAAAEAAAAAAAAAAv//////////FAAAAAAAAAABAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8kAAAAAAAAAAEAAAAAAAAAAv//////////HQAAAAAAAAABAAAAAAAAAAL//////////w4AAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////wkAAAAAAAAAAwAAAAAAAAAB//////////8SAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////yUAAAAAAAAAAQAAAAAAAAAC//////////8eAAAAAAAAAAEAAAAAAAAAAv//////////EwAAAAAAAAABAAAAAAAAAAH//////////ycAAAAAAAAAAQAAAAAAAAAC//////////8gAAAAAAAAAAEAAAAAAAAAAv//////////DAAAAAAAAAABAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JQAAAAAAAAABAAAAAAAAAAL//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8TAAAAAAAAAAEAAAAAAAAAAf//////////KAAAAAAAAAABAAAAAAAAAAL//////////yEAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACoAAAAAAAAAAwAAAAAAAADii4MWAAAAAAAAAAAAKwAAAAAAAAADAAAAAAAAAHVuaQMAAAABLAAAAAAAAAAAAAECAAAAAAAAAAMAAAAAAAAA4ouDAwAAAAAAAABwdDEB//////////8GAAAAAAAAAAMAAAAAAAAAAv//////////CAAAAAAAAAAAAAAAAAAAAAH//////////yQAAAAAAAAAAQAAAAAAAAAC//////////8dAAAAAAAAAAEAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAQAAAAAAAAAB//////////8lAAAAAAAAAAEAAAAAAAAAAv//////////HgAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////DAAAAAAAAAADAAAAAAAAAAH//////////xsAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////JQAAAAAAAAABAAAAAAAAAAL//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8UAAAAAAAAAAEAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////yQAAAAAAAAAAQAAAAAAAAAC//////////8dAAAAAAAAAAEAAAAAAAAAAv//////////DgAAAAAAAAABAAAAAAAAAAH//////////w8AAAAAAAAAAwAAAAAAAAAC//////////8QAAAAAAAAAAEAAAAAAAAAAf//////////JgAAAAAAAAABAAAAAAAAAAL//////////x8AAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////woAAAAAAAAAAwAAAAAAAAAB//////////8bAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////yUAAAAAAAAAAQAAAAAAAAAC//////////8eAAAAAAAAAAEAAAAAAAAAAv//////////FAAAAAAAAAABAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8mAAAAAAAAAAEAAAAAAAAAAv//////////HwAAAAAAAAABAAAAAAAAAAL//////////wsAAAAAAAAAAQAAAAAAAAAB//////////8bAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////yYAAAAAAAAAAQAAAAAAAAAC//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////FAAAAAAAAAABAAAAAAAAAAH//////////ycAAAAAAAAAAQAAAAAAAAAC//////////8gAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAL//////////wcAAAAAAAAAAQAAAAAAAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAsAAAAAAAAAAkAAAAAAAAAdGhtX2VtcHR5CAAAAAEtAAAAAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAAAAAAAAAAAAf//////////IQAAAAAAAAABAAAAAAAAAAL//////////xoAAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////ykAAAAAAAAAAwAAAAAAAAABIAAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////IQAAAAAAAAABAAAAAAAAAAL//////////xoAAAAAAAAAAQAAAAAAAAAC//////////8iAAAAAAAAAAEAAAAAAAAAASEAAAAAAAAABAAAAAAAAAABAAAAAAAAAAH//////////yoAAAAAAAAAAQAAAAAAAAAC//////////8kAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAEAAAAAAAAAGgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAALQAAAAAAAAAIAAAAAAAAAHRobV9wYWlyCAAAAAEuAAAAAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAAAAAAAAAAAAf//////////IQAAAAAAAAABAAAAAAAAAAL//////////xoAAAAAAAAAAQAAAAAAAAAB//////////8OAAAAAAAAAAMAAAAAAAAAAv//////////DwAAAAAAAAABAAAAAAAAAAH//////////yIAAAAAAAAAAQAAAAAAAAAC//////////8bAAAAAAAAAAEAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////DAAAAAAAAAADAAAAAAAAAAH//////////xsAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////HwAAAAAAAAABAAAAAAAAAAL//////////xgAAAAAAAAAAQAAAAAAAAAC//////////8UAAAAAAAAAAEAAAAAAAAAAf//////////BAAAAAAAAAABAAAAAAAAAAH//////////ysAAAAAAAAABQAAAAAAAAAC//////////8mAAAAAAAAAAEAAAAAAAAAASAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////yEAAAAAAAAAAQAAAAAAAAAC//////////8aAAAAAAAAAAEAAAAAAAAAAv//////////JwAAAAAAAAABAAAAAAAAAAEhAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8iAAAAAAAAAAEAAAAAAAAAAv//////////GwAAAAAAAAABAAAAAAAAAAL//////////ygAAAAAAAAAAQAAAAAAAAAC//////////8OAAAAAAAAAAEAAAAAAAAAAf//////////DQAAAAAAAAADAAAAAAAAAAL//////////wYAAAAAAAAAAQAAAAAAAAAB//////////8JAAAAAAAAAAMAAAAAAAAAAf//////////EgAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAL//////////xMAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////IQAAAAAAAAABAAAAAAAAAAL//////////xoAAAAAAAAAAQAAAAAAAAAC//////////8MAAAAAAAAAAEAAAAAAAAAAf//////////EgAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAL//////////xMAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////IgAAAAAAAAABAAAAAAAAAAL//////////xsAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAMAAAAAAAAAGgAAAAAAAAAbAAAAAAAAABgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAC4AAAAAAAAACQAAAAAAAAB0aG1fdW5pb24IAAAAAS8AAAAAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAAAAAAAAAAAB//////////8hAAAAAAAAAAEAAAAAAAAAAv//////////GgAAAAAAAAABAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAEAAAAAAAAAAf//////////HwAAAAAAAAABAAAAAAAAAAL//////////xgAAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////wwAAAAAAAAAAwAAAAAAAAAB//////////8bAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////x8AAAAAAAAAAQAAAAAAAAAC//////////8YAAAAAAAAAAEAAAAAAAAAAv//////////FAAAAAAAAAABAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8sAAAAAAAAAAIAAAAAAAAAAv//////////KgAAAAAAAAABAAAAAAAAAAEgAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8hAAAAAAAAAAEAAAAAAAAAAv//////////GgAAAAAAAAABAAAAAAAAAAL//////////w4AAAAAAAAAAQAAAAAAAAAB//////////8PAAAAAAAAAAMAAAAAAAAAAv//////////EAAAAAAAAAABAAAAAAAAAAH//////////yAAAAAAAAAAAQAAAAAAAAAC//////////8ZAAAAAAAAAAEAAAAAAAAAAf//////////DQAAAAAAAAADAAAAAAAAAAL//////////wYAAAAAAAAAAQAAAAAAAAAB//////////8KAAAAAAAAAAMAAAAAAAAAAf//////////GwAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAL//////////xQAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////IAAAAAAAAAABAAAAAAAAAAL//////////xkAAAAAAAAAAQAAAAAAAAAC//////////8LAAAAAAAAAAEAAAAAAAAAAf//////////GwAAAAAAAAADAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8gAAAAAAAAAAEAAAAAAAAAAv//////////GQAAAAAAAAABAAAAAAAAAAL//////////xQAAAAAAAAAAQAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////IQAAAAAAAAABAAAAAAAAAAL//////////xoAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAAMAAAAAAAAAGgAAAAAAAAAYAAAAAAAAABkAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAFQAAAAAAAAAcAAAAAAAAAP////////////////////8DAAAAAAAAACwAAAAAAAAALQAAAAAAAAAuAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=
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
  Variable Placeholders
    pv1
    pv2
    pv3
  Term Placeholders
    pt1
    pt2
  Long Terms
    empty_set "∅" := ε pv1 ∀ pv2 ( pv2 ∉ pv1 )
  Long Function Macros
    pair "{ pt1 , pt2 }" := ε pv1 ∀ pv2 ( pv2 ∈ pv1 ⇔ ( pv2 = pt1 ∨ pv2 = pt2 ) )
    uni "⋃ pt1" := ε pv1 ∀ pv2 ( pv2 ∈ pv1 ⇔ ∃ pv3 ( pv2 ∈ pv3 ∧ pv3 ∈ pt1 ) )
  Short Formulas
    thm_empty := ∀ x ( x ∉ ∅ )
    thm_pair := ∀ x ∀ y ∀ w ( w ∈ { x , y } ⇔ ( w = x ∨ w = y ) )
    thm_union := ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) )
  Long Relation Macros
    notin "pt1 ∉ pt2" := ¬ ( pt1 ∈ pt2 )
  Proven Formulas
    thm_empty
    thm_pair
    thm_union
```

## Goal Formulas
- A ∪ ∅ = A

## Allowed Commands
- cv, cpt, def_f, def_r, ua, ir, apply, mission, fold, intro, exit

## Allowed Axioms
- E1, E3, Q1, Q2, extension

## Allowed Rules
- QR1, QR2, PC, PC1, PC2

## Hints
1. Define the term or function macro with 'def_f bunion "bu1 ∪ bu2" ⋃ { bu1 , bu2 }'.
2. State the formula or relation macro with 'def_r lem1 ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A )'.
3. Open a proof mission with 'mission lem1'.
4. Introduce or instantiate the quantifier with 'intro z g2'.
5. Expand the macro definition with 'fold bunion'.
6. State the formula or relation macro with 'def_r q1_ux ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )'.
7. State the formula or relation macro with 'def_r ux ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )'.
8. Introduce or instantiate the quantifier with 'intro ux z uz'.
9. Introduce or instantiate the quantifier with 'intro thm_pair A p1'.
10. State the formula or relation macro with 'def_r q1_p2 ( ∀ y ∀ w ( w ∈ { A , y } ⇔ ( w = A ∨ w = y ) ) ) ⇒ ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )'.
11. State the formula or relation macro with 'def_r p2 ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )'.
12. Introduce or instantiate the quantifier with 'intro p2 A pA'.
13. Introduce or instantiate the quantifier with 'intro p2 u pu'.
14. Introduce or instantiate the quantifier with 'intro thm_empty z ez'.
15. Expand the macro definition with 'fold notin 1 ez ez_neg'.
16. State the formula or relation macro with 'def_r ea A = A'.
17. State the formula or relation macro with 'def_r ez_eq z = z'.
18. State the formula or relation macro with 'def_r q2 ( z ∈ A ∧ A ∈ { A , ∅ } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } )'.
19. State the formula or relation macro with 'def_r e3a ( z = z ∧ u = A ) ⇒ ( z ∈ u ⇒ z ∈ A )'.
20. State the formula or relation macro with 'def_r e3v ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 )'.
21. State the formula or relation macro with 'def_r imp_e3 z = z ⇒ ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )'.
22. State the formula or relation macro with 'def_r imp_e3_all z = z ⇒ ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )'.
23. State the formula or relation macro with 'def_r e3v_all ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )'.
24. State the formula or relation macro with 'def_r q1_e3 ( ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) ) ) ⇒ ( ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ ) )'.
25. State the formula or relation macro with 'def_r e3b ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ )'.
26. State the formula or relation macro with 'def_r p1_imp ( z ∈ u ∧ u ∈ { A , ∅ } ) ⇒ z ∈ A'.
27. State the formula or relation macro with 'def_r p2_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } ) ) ⇒ z ∈ A'.
28. State the formula or relation macro with 'def_r ext_all ∀ v1 ∀ v2 ( ( ∀ x ( x ∈ v1 ⇔ x ∈ v2 ) ) ⇒ v1 = v2 )'.
29. State the formula or relation macro with 'def_r q1a ( ∀ v1 ∀ v2 ( ( ∀ x ( x ∈ v1 ⇔ x ∈ v2 ) ) ⇒ v1 = v2 ) ) ⇒ ∀ v2 ( ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ v2 ) ) ⇒ A ∪ ∅ = v2 )'.
30. State the formula or relation macro with 'def_r ext_1 ∀ v2 ( ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ v2 ) ) ⇒ A ∪ ∅ = v2 )'.
31. State the formula or relation macro with 'def_r q1b ( ∀ v2 ( ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ v2 ) ) ⇒ A ∪ ∅ = v2 ) ) ⇒ ( ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A ) ) ⇒ A ∪ ∅ = A )'.
32. State the formula or relation macro with 'def_r ext ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A ) ) ⇒ A ∪ ∅ = A'.
33. State the formula or relation macro with 'def_r goal A ∪ ∅ = A'.
34. Create placeholder object(s) with 'cpt bu1 bu2'.
35. Define term/function macro with 'def_f bunion "bu1 ∪ bu2" ⋃ { bu1 , bu2 }'.
36. Define formula/relation macro with 'def_r lem1 ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A )'.
37. Open a sub-proof mission with 'mission lem1'.
38. Strip quantifier / introduce witness with 'intro z g2'.
39. Expand/fold definition with 'fold bunion'.
40. Define formula/relation macro with 'def_r q1_ux ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )'.
41. Prove using axiom with 'ua q1_ux Q1'.
42. Define formula/relation macro with 'def_r ux ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )'.
43. Prove using inference rule with 'ir ux PC2 thm_union q1_ux'.
44. Strip quantifier / introduce witness with 'intro ux z uz'.
45. Strip quantifier / introduce witness with 'intro thm_pair A p1'.
46. Define formula/relation macro with 'def_r q1_p2 ( ∀ y ∀ w ( w ∈ { A , y } ⇔ ( w = A ∨ w = y ) ) ) ⇒ ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )'.
47. Prove using axiom with 'ua q1_p2 Q1'.
48. Define formula/relation macro with 'def_r p2 ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )'.
49. Prove using inference rule with 'ir p2 PC2 p1 q1_p2'.
50. Strip quantifier / introduce witness with 'intro p2 A pA'.
51. Strip quantifier / introduce witness with 'intro p2 u pu'.
52. Strip quantifier / introduce witness with 'intro thm_empty z ez'.
53. Expand/fold definition with 'fold notin 1 ez ez_neg'.
54. Define formula/relation macro with 'def_r ea A = A'.
55. Prove using axiom with 'ua ea E1'.
56. Define formula/relation macro with 'def_r ez_eq z = z'.
57. Prove using axiom with 'ua ez_eq E1'.
58. Define formula/relation macro with 'def_r q2 ( z ∈ A ∧ A ∈ { A , ∅ } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } )'.
59. Prove using axiom with 'ua q2 Q2'.
60. Define formula/relation macro with 'def_r e3a ( z = z ∧ u = A ) ⇒ ( z ∈ u ⇒ z ∈ A )'.
61. Prove using axiom with 'ua e3a E3'.
62. Define formula/relation macro with 'def_r e3v ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 )'.
63. Prove using axiom with 'ua e3v E3'.
64. Define formula/relation macro with 'def_r imp_e3 z = z ⇒ ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )'.
65. Prove using inference rule with 'ir imp_e3 PC2 e3v'.
66. Define formula/relation macro with 'def_r imp_e3_all z = z ⇒ ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )'.
67. Prove using inference rule with 'ir imp_e3_all QR1 imp_e3'.
68. Define formula/relation macro with 'def_r e3v_all ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )'.
69. Prove using inference rule with 'ir e3v_all PC2 ez_eq imp_e3_all'.
70. Define formula/relation macro with 'def_r q1_e3 ( ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) ) ) ⇒ ( ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ ) )'.
71. Prove using axiom with 'ua q1_e3 Q1'.
72. Define formula/relation macro with 'def_r e3b ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ )'.
73. Prove using inference rule with 'ir e3b PC2 e3v_all q1_e3'.
74. Define formula/relation macro with 'def_r p1_imp ( z ∈ u ∧ u ∈ { A , ∅ } ) ⇒ z ∈ A'.
75. Prove using inference rule with 'ir p1_imp PC2 pu ez_neg ez_eq e3a e3b'.
76. Define formula/relation macro with 'def_r p2_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } ) ) ⇒ z ∈ A'.
77. Prove using inference rule with 'ir p2_ex QR2 p1_imp'.
78. Prove the active mission target with 'apply PC2 uz pA ea q2 p2_ex'.
79. Define formula/relation macro with 'def_r ext ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A ) ) ⇒ A ∪ ∅ = A'.
80. Prove using axiom with 'ua ext extension'.
81. Define formula/relation macro with 'def_r goal A ∪ ∅ = A'.
82. Prove using inference rule with 'ir goal PC2 lem1 ext'.

## Walkthrough
```itp
cpt bu1 bu2
def_f bunion "bu1 ∪ bu2" ⋃ { bu1 , bu2 }
def_r lem1 ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A )
mission lem1
intro z g2
fold bunion
def_r q1_ux ( ∀ x ∀ w ( w ∈ ⋃ x ⇔ ∃ u ( w ∈ u ∧ u ∈ x ) ) ) ⇒ ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )
ua q1_ux Q1
def_r ux ∀ w ( w ∈ ⋃ { A , ∅ } ⇔ ∃ u ( w ∈ u ∧ u ∈ { A , ∅ } ) )
ir ux PC2 thm_union q1_ux
intro ux z uz
intro thm_pair A p1
def_r q1_p2 ( ∀ y ∀ w ( w ∈ { A , y } ⇔ ( w = A ∨ w = y ) ) ) ⇒ ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )
ua q1_p2 Q1
def_r p2 ∀ w ( w ∈ { A , ∅ } ⇔ ( w = A ∨ w = ∅ ) )
ir p2 PC2 p1 q1_p2
intro p2 A pA
intro p2 u pu
intro thm_empty z ez
fold notin 1 ez ez_neg
def_r ea A = A
ua ea E1
def_r ez_eq z = z
ua ez_eq E1
def_r q2 ( z ∈ A ∧ A ∈ { A , ∅ } ) ⇒ ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } )
ua q2 Q2
def_r e3a ( z = z ∧ u = A ) ⇒ ( z ∈ u ⇒ z ∈ A )
ua e3a E3
def_r e3v ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 )
ua e3v E3
def_r imp_e3 z = z ⇒ ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )
ir imp_e3 PC2 e3v
def_r imp_e3_all z = z ⇒ ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )
ir imp_e3_all QR1 imp_e3
def_r e3v_all ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) )
ir e3v_all PC2 ez_eq imp_e3_all
def_r q1_e3 ( ∀ v1 ( ( z = z ∧ u = v1 ) ⇒ ( z ∈ u ⇒ z ∈ v1 ) ) ) ⇒ ( ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ ) )
ua q1_e3 Q1
def_r e3b ( z = z ∧ u = ∅ ) ⇒ ( z ∈ u ⇒ z ∈ ∅ )
ir e3b PC2 e3v_all q1_e3
def_r p1_imp ( z ∈ u ∧ u ∈ { A , ∅ } ) ⇒ z ∈ A
ir p1_imp PC2 pu ez_neg ez_eq e3a e3b
def_r p2_ex ( ∃ u ( z ∈ u ∧ u ∈ { A , ∅ } ) ) ⇒ z ∈ A
ir p2_ex QR2 p1_imp
apply PC2 uz pA ea q2 p2_ex
def_r ext ( ∀ x ( x ∈ A ∪ ∅ ⇔ x ∈ A ) ) ⇒ A ∪ ∅ = A
ua ext extension
def_r goal A ∪ ∅ = A
ir goal PC2 lem1 ext
```
