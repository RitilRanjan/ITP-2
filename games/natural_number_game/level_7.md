# Level 7: Multiplication by Zero: 0 ⋅ x = 0

## Theory: PA

## Initial State
```zfcstate
WkZDMQIAAAACBgAAAAAAAAACAAAAAAAAAFBGBQAAAAAAAAABAAAAAAAAAEYEAAAAAAAAAAEAAAAAAAAAVgMAAAAAAAAAAQAAAAAAAABVAgAAAAAAAAABAAAAAAAAAFQBAAAAAAAAAAEAAAAAAAAAUAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACkAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAAAAAAAAQAAAAAAAAAEAAAAAAAAAAAAAAAAAAIAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAUAAAAAAAAAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAwAAAAAAAAAAAAAAAAAEAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAACAAAAAAAAAAAAAAAAAAUAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAAHAAAAAAAAAAAAAAAAAAYAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAgAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAcAAAAAAAAAAQAAAAAAAAADAAAAAAAAAAkAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAAAAAAAAAgAAAAAAAAABAAAAAAAAAACAAAAAAAAAAoAAAAAAAAABAAAAAAAAAAAAAAAAAAJAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAAAAAAAAAKAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAAsAAAAAAAAABAAAAAAAAAAAAAAAAAALAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA0AAAAAAAAABAAAAAAAAAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAEAAAAAAAAAA4AAAAAAAAABAAAAAAAAAAAAAAAAAANAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAGAAAAAAAAAAQAAAAAAAAABwAAAAAAAAAAAAAAAAAOAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAPAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAPAAAAAAAAAAQAAAAAAAAAAwAAAAAAAAAQAAAAAAAAAAMAAAAAAAAABAAAAAAAAAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAASAAAAAAAAAAAAAAAAABEAAAAAAAAABAAAAAAAAAABAAAAAAAAABEAAAAAAAAAAAAAAAAAEgAAAAAAAAAEAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAATAAAAAAAAAAEAAAAAAAAAAAAAAAAAEwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABgAAAAAAAAAFAAAAAAAAAAcAAAAAAAAAAAAAAAAAFAAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAALAAAAAAAAAAUAAAAAAAAAAAAAAAAAFQAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAMAAAAAAAAAAUAAAAAAAAAAAAAAAAAFgAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAANAAAAAAAAAAUAAAAAAAAAAAAAAAAAFwAAAAAAAAAFAAAAAAAAAAMAAAAAAAAABQAAAAAAAAAOAAAAAAAAAAUAAAAAAAAAAAAAAAAAGAAAAAAAAAAFAAAAAAAAAAIAAAAAAAAACgAAAAAAAAAFAAAAAAAAAAAAAAAAABkAAAAAAAAABQAAAAAAAAABAAAAAAAAABIAAAAAAAAAAAAAAAAAGgAAAAAAAAAFAAAAAAAAAAEAAAAAAAAAEQAAAAAAAAAAAAAAAAAbAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAVAAAAAAAAAAAAAAAAABwAAAAAAAAAAQAAAAAAAAACAAAAAAAAABQAAAAAAAAAAQAAAAAAAAAAAAAAAAAdAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAWAAAAAAAAAAAAAAAAAB4AAAAAAAAAAwAAAAAAAAABAAAAAAAAABcAAAAAAAAAAAAAAAAAHwAAAAAAAAADAAAAAAAAAAEAAAAAAAAAGAAAAAAAAAAAAAAAAAAgAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAZAAAAAAAAAAAAAAAAACEAAAAAAAAAAQAAAAAAAAABAAAAAAAAABoAAAAAAAAAAAAAAAAAIgAAAAAAAAACAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAbAAAAAAAAAAEAAAAAAAAAAAAAAAEDAAAAAAAAABkAAAAAAAAA//////////8aAAAAAAAAAAEcAAAAAAAAACMAAAAAAAAAAgAAAAAAAAADAAAAAAAAAAEAAAAAAAAAHQAAAAAAAAABAAAAAAAAAAAAAAABAwAAAAAAAAAZAAAAAAAAAP//////////GgAAAAAAAAABHgAAAAAAAAAkAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAfAAAAAAAAAAAAAAABAQAAAAAAAAD//////////wEfAAAAAAAAACUAAAAAAAAABAAAAAAAAAABAAAAAAAAACAAAAAAAAAAAAAAAAEBAAAAAAAAAP//////////ASAAAAAAAAAAJgAAAAAAAAAEAAAAAAAAAAEAAAAAAAAAIQAAAAAAAAAAAAAAAQEAAAAAAAAA//////////8BIQAAAAAAAAAnAAAAAAAAAAQAAAAAAAAAAQAAAAAAAAAiAAAAAAAAAAAAAAABAQAAAAAAAAD//////////wEiAAAAAAAAACgAAAAAAAAABAAAAAAAAAABAAAAAAAAACMAAAAAAAAAAAAAAAEBAAAAAAAAAP//////////ASMAAAAAAAAAJAAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAUBcAAAAAAAAAAAABAAAAAAAAAAEAAAAAAAAAVBcAAAAAAAAAAAACAAAAAAAAAAEAAAAAAAAAVRcAAAAAAAAAAAADAAAAAAAAAAEAAAAAAAAAVhcAAAAAAAAAAAAEAAAAAAAAAAEAAAAAAAAARhcAAAAAAAAAAAAFAAAAAAAAAAIAAAAAAAAAUEYXAAAAAAAAAAAABgAAAAAAAAABAAAAAAAAACgWAAAAAAAAAAAABwAAAAAAAAABAAAAAAAAACkWAAAAAAAAAAAACAAAAAAAAAACAAAAAAAAAM61FgAAAAAAAAAAAAkAAAAAAAAAAgAAAAAAAADOuRYAAAAAAAAAAAAKAAAAAAAAAAIAAAAAAAAAwqwWAAAAAAAAAAAACwAAAAAAAAADAAAAAAAAAOKIpxYAAAAAAAAAAAAMAAAAAAAAAAMAAAAAAAAA4oioFgAAAAAAAAAAAA0AAAAAAAAAAwAAAAAAAADih5IWAAAAAAAAAAAADgAAAAAAAAADAAAAAAAAAOKHlBYAAAAAAAAAAAAPAAAAAAAAAAMAAAAAAAAA4oiAFgAAAAAAAAAAABAAAAAAAAAAAwAAAAAAAADiiIMWAAAAAAAAAAAAEQAAAAAAAAADAAAAAAAAAOKKpRYAAAAAAAAAAAASAAAAAAAAAAMAAAAAAAAA4oqkFgAAAAAAAAAAABMAAAAAAAAAAQAAAAAAAAA9FgAAAAAAAAAAABQAAAAAAAAAAQAAAAAAAABTFgAAAAAAAAAAABUAAAAAAAAAAQAAAAAAAAAwAAAAAAAAAAAAABYAAAAAAAAAAQAAAAAAAAB4AQAAAAAAAAAAABcAAAAAAAAAAQAAAAAAAAB5AQAAAAAAAAAAABgAAAAAAAAAAQAAAAAAAAB6AQAAAAAAAAAAABkAAAAAAAAAAwAAAAAAAABwdDENAAAAAAAAAAAAGgAAAAAAAAADAAAAAAAAAHB0Mg0AAAAAAAAAAAAbAAAAAAAAAAEAAAAAAAAAKxYAAAAAAAAAAAAcAAAAAAAAAAMAAAAAAAAAYWRkBQAAAAEiAAAAAAAAAAAAAQMAAAAAAAAAAwAAAAAAAABwdDEBAAAAAAAAACsDAAAAAAAAAHB0MgAAHQAAAAAAAAADAAAAAAAAAOKLhRYAAAAAAAAAAAAeAAAAAAAAAAMAAAAAAAAAbXVsBQAAAAEjAAAAAAAAAAAAAQMAAAAAAAAAAwAAAAAAAABwdDEDAAAAAAAAAOKLhQMAAAAAAAAAcHQyAAAfAAAAAAAAAAgAAAAAAAAAYWRkX3plcm8IAAAAASQAAAAAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAAAAAAAAAAAB//////////8dAAAAAAAAAAEAAAAAAAAAAv//////////FgAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////EgAAAAAAAAADAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8iAAAAAAAAAAMAAAAAAAAAARkAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8WAAAAAAAAAAEAAAAAAAAAAv//////////GwAAAAAAAAABAAAAAAAAAAEaAAAAAAAAABsAAAAAAAAAAQAAAAAAAAAC//////////8VAAAAAAAAAAEAAAAAAAAAAv//////////EwAAAAAAAAABAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8dAAAAAAAAAAEAAAAAAAAAAv//////////FgAAAAAAAAABAAAAAAAAAAL//////////wcAAAAAAAAAAQAAAAAAAAABAAAAAAAAAAABAAAAAAAAABYAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACAAAAAAAAAACAAAAAAAAABtdWxfemVybwgAAAABJQAAAAAAAAAAAAAB//////////8OAAAAAAAAAAMAAAAAAAAAAv//////////DwAAAAAAAAAAAAAAAAAAAAH//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8WAAAAAAAAAAEAAAAAAAAAAf//////////DQAAAAAAAAADAAAAAAAAAAL//////////wYAAAAAAAAAAQAAAAAAAAAB//////////8SAAAAAAAAAAMAAAAAAAAAAf//////////BAAAAAAAAAABAAAAAAAAAAH//////////yMAAAAAAAAAAwAAAAAAAAABGQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////HQAAAAAAAAABAAAAAAAAAAL//////////xYAAAAAAAAAAQAAAAAAAAAC//////////8dAAAAAAAAAAEAAAAAAAAAARoAAAAAAAAAGwAAAAAAAAABAAAAAAAAAAL//////////xUAAAAAAAAAAQAAAAAAAAAC//////////8TAAAAAAAAAAEAAAAAAAAAAf//////////GwAAAAAAAAABAAAAAAAAAAL//////////xUAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAQAAAAAAAAAWAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAhAAAAAAAAAAgAAAAAAAAAbXVsX3N1Y2MIAAAAASYAAAAAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAAAAAAAAAAAB//////////8dAAAAAAAAAAEAAAAAAAAAAv//////////FgAAAAAAAAABAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAEAAAAAAAAAAf//////////HgAAAAAAAAABAAAAAAAAAAL//////////xcAAAAAAAAAAQAAAAAAAAAB//////////8NAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8EAAAAAAAAAAEAAAAAAAAAAf//////////IwAAAAAAAAADAAAAAAAAAAEZAAAAAAAAAAMAAAAAAAAAAQAAAAAAAAAB//////////8dAAAAAAAAAAEAAAAAAAAAAv//////////FgAAAAAAAAABAAAAAAAAAAL//////////x0AAAAAAAAAAQAAAAAAAAABGgAAAAAAAAAcAAAAAAAAAAIAAAAAAAAAAv//////////FAAAAAAAAAABAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8eAAAAAAAAAAEAAAAAAAAAAv//////////FwAAAAAAAAABAAAAAAAAAAL//////////xMAAAAAAAAAAQAAAAAAAAAB//////////8EAAAAAAAAAAEAAAAAAAAAAf//////////IgAAAAAAAAADAAAAAAAAAAEZAAAAAAAAAAUAAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////BAAAAAAAAAABAAAAAAAAAAH//////////yMAAAAAAAAAAwAAAAAAAAABGQAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////HQAAAAAAAAABAAAAAAAAAAL//////////xYAAAAAAAAAAQAAAAAAAAAC//////////8dAAAAAAAAAAEAAAAAAAAAARoAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8XAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAL//////////xsAAAAAAAAAAQAAAAAAAAABGgAAAAAAAAADAAAAAAAAAAEAAAAAAAAAAf//////////HQAAAAAAAAABAAAAAAAAAAL//////////xYAAAAAAAAAAQAAAAAAAAAC//////////8HAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAAAAgAAAAAAAAAWAAAAAAAAABcAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACIAAAAAAAAACAAAAAAAAABhZGRfY29uZwgAAAABJwAAAAAAAAAAAAAB//////////8OAAAAAAAAAAMAAAAAAAAAAv//////////DwAAAAAAAAAAAAAAAAAAAAH//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8WAAAAAAAAAAEAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAQAAAAAAAAAB//////////8eAAAAAAAAAAEAAAAAAAAAAv//////////FwAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////CwAAAAAAAAADAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////HQAAAAAAAAABAAAAAAAAAAL//////////xYAAAAAAAAAAQAAAAAAAAAC//////////8TAAAAAAAAAAEAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8XAAAAAAAAAAEAAAAAAAAAAv//////////DQAAAAAAAAABAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8FAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8iAAAAAAAAAAMAAAAAAAAAARkAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8WAAAAAAAAAAEAAAAAAAAAAv//////////GwAAAAAAAAABAAAAAAAAAAEaAAAAAAAAABsAAAAAAAAAAQAAAAAAAAAC//////////8VAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAL//////////xMAAAAAAAAAAQAAAAAAAAAB//////////8FAAAAAAAAAAMAAAAAAAAAAv//////////BgAAAAAAAAABAAAAAAAAAAH//////////wQAAAAAAAAAAQAAAAAAAAAB//////////8iAAAAAAAAAAMAAAAAAAAAARkAAAAAAAAAAwAAAAAAAAABAAAAAAAAAAH//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8XAAAAAAAAAAEAAAAAAAAAAv//////////GwAAAAAAAAABAAAAAAAAAAEaAAAAAAAAABsAAAAAAAAAAQAAAAAAAAAC//////////8VAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAL//////////wcAAAAAAAAAAQAAAAAAAAABAAAAAAAAAAACAAAAAAAAABYAAAAAAAAAFwAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAIwAAAAAAAAAIAAAAAAAAAHRyYW5zX2VxCAAAAAEoAAAAAAAAAAAAAAH//////////w4AAAAAAAAAAwAAAAAAAAAC//////////8PAAAAAAAAAAAAAAAAAAAAAf//////////HQAAAAAAAAABAAAAAAAAAAL//////////xYAAAAAAAAAAQAAAAAAAAAB//////////8OAAAAAAAAAAMAAAAAAAAAAv//////////DwAAAAAAAAABAAAAAAAAAAH//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8XAAAAAAAAAAEAAAAAAAAAAf//////////DgAAAAAAAAADAAAAAAAAAAL//////////w8AAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////CwAAAAAAAAADAAAAAAAAAAH//////////w0AAAAAAAAAAwAAAAAAAAAC//////////8GAAAAAAAAAAEAAAAAAAAAAf//////////CgAAAAAAAAADAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////HQAAAAAAAAABAAAAAAAAAAL//////////xYAAAAAAAAAAQAAAAAAAAAC//////////8TAAAAAAAAAAEAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////x4AAAAAAAAAAQAAAAAAAAAC//////////8XAAAAAAAAAAEAAAAAAAAAAv//////////CwAAAAAAAAABAAAAAAAAAAH//////////xIAAAAAAAAAAwAAAAAAAAAB//////////8DAAAAAAAAAAEAAAAAAAAAAf//////////HgAAAAAAAAABAAAAAAAAAAL//////////xcAAAAAAAAAAQAAAAAAAAAC//////////8TAAAAAAAAAAEAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////x8AAAAAAAAAAQAAAAAAAAAC//////////8YAAAAAAAAAAEAAAAAAAAAAv//////////BwAAAAAAAAABAAAAAAAAAAL//////////w0AAAAAAAAAAQAAAAAAAAAB//////////8SAAAAAAAAAAMAAAAAAAAAAf//////////AwAAAAAAAAABAAAAAAAAAAH//////////x0AAAAAAAAAAQAAAAAAAAAC//////////8WAAAAAAAAAAEAAAAAAAAAAv//////////EwAAAAAAAAABAAAAAAAAAAH//////////wMAAAAAAAAAAQAAAAAAAAAB//////////8fAAAAAAAAAAEAAAAAAAAAAv//////////GAAAAAAAAAABAAAAAAAAAAL//////////wcAAAAAAAAAAQAAAAAAAAABAAAAAAAAAAADAAAAAAAAABYAAAAAAAAAFwAAAAAAAAAYAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAAAAAAAABYAAAAAAAAAHQAAAAAAAAD/////////////////////BQAAAAAAAAAfAAAAAAAAACAAAAAAAAAAIQAAAAAAAAAiAAAAAAAAACMAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==
```

## Preloaded Environment
```text
Environment 0 (root)
  Natural Variables
    x
    y
    z
  Term Placeholders
    pt1
    pt2
  Long Function Schemas
    add "pt1 + pt2"
    mul "pt1 ⋅ pt2"
  Short Formulas
    add_zero := ∀ x ( x + 0 = x )
    mul_zero := ∀ x ( x ⋅ 0 = 0 )
    mul_succ := ∀ x ∀ y ( x ⋅ S y = ( x ⋅ y ) + x )
    add_cong := ∀ x ∀ y ( x = y ⇒ ( x + 0 ) = ( y + 0 ) )
    trans_eq := ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z )
  Proven Formulas
    add_zero
    mul_zero
    mul_succ
    add_cong
    trans_eq
```

## Goal Formulas
- ∀ x ( 0 ⋅ x = 0 )

## Allowed Commands
- cv, def_r, ua, ir, apply, intro

## Allowed Axioms
- E1, Q1, PA_ind

## Allowed Rules
- PC, PC1, PC2, QR1

## Hints
1. State the formula or relation macro with 'def_r z0 0 = 0'.
2. State the formula or relation macro with 'def_r q1_bz ( ∀ x ( x ⋅ 0 = 0 ) ) ⇒ ( 0 ⋅ 0 = 0 )'.
3. State the formula or relation macro with 'def_r base 0 ⋅ 0 = 0'.
4. State the formula or relation macro with 'def_r q1_s1 ( ∀ x ∀ y ( x ⋅ S y = ( x ⋅ y ) + x ) ) ⇒ ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )'.
5. State the formula or relation macro with 'def_r s1 ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )'.
6. Introduce or instantiate the quantifier with 'intro s1 x sx'.
7. State the formula or relation macro with 'def_r q1_c1 ( ∀ x ∀ y ( x = y ⇒ ( x + 0 ) = ( y + 0 ) ) ) ⇒ ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )'.
8. State the formula or relation macro with 'def_r c1 ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )'.
9. State the formula or relation macro with 'def_r q1_c2 ( ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) ) ) ⇒ ( ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) )'.
10. State the formula or relation macro with 'def_r c2 ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 )'.
11. State the formula or relation macro with 'def_r q1_az ( ∀ x ( x + 0 = x ) ) ⇒ ( 0 + 0 = 0 )'.
12. State the formula or relation macro with 'def_r az 0 + 0 = 0'.
13. State the formula or relation macro with 'def_r q1_t1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
14. State the formula or relation macro with 'def_r t1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
15. State the formula or relation macro with 'def_r q1_t2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
16. State the formula or relation macro with 'def_r t2 ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
17. State the formula or relation macro with 'def_r q1_t3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 ) )'.
18. State the formula or relation macro with 'def_r t3 ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 )'.
19. State the formula or relation macro with 'def_r q1_u1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
20. State the formula or relation macro with 'def_r u1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
21. State the formula or relation macro with 'def_r q1_u2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
22. State the formula or relation macro with 'def_r u2 ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
23. State the formula or relation macro with 'def_r q1_u3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0 )'.
24. State the formula or relation macro with 'def_r u3 ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0'.
25. State the formula or relation macro with 'def_r qr_in 0 = 0 ⇒ ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )'.
26. State the formula or relation macro with 'def_r qr_all 0 = 0 ⇒ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )'.
27. State the formula or relation macro with 'def_r ind ( ( 0 ⋅ 0 = 0 ) ∧ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) ) ) ⇒ ∀ x ( 0 ⋅ x = 0 )'.
28. State the formula or relation macro with 'def_r goal ∀ x ( 0 ⋅ x = 0 )'.
29. Define formula/relation macro with 'def_r z0 0 = 0'.
30. Prove using axiom with 'ua z0 E1'.
31. Define formula/relation macro with 'def_r q1_bz ( ∀ x ( x ⋅ 0 = 0 ) ) ⇒ ( 0 ⋅ 0 = 0 )'.
32. Prove using axiom with 'ua q1_bz Q1'.
33. Define formula/relation macro with 'def_r base 0 ⋅ 0 = 0'.
34. Prove using inference rule with 'ir base PC2 mul_zero q1_bz'.
35. Define formula/relation macro with 'def_r q1_s1 ( ∀ x ∀ y ( x ⋅ S y = ( x ⋅ y ) + x ) ) ⇒ ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )'.
36. Prove using axiom with 'ua q1_s1 Q1'.
37. Define formula/relation macro with 'def_r s1 ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )'.
38. Prove using inference rule with 'ir s1 PC2 mul_succ q1_s1'.
39. Strip quantifier / introduce witness with 'intro s1 x sx'.
40. Define formula/relation macro with 'def_r q1_c1 ( ∀ x ∀ y ( x = y ⇒ ( x + 0 ) = ( y + 0 ) ) ) ⇒ ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )'.
41. Prove using axiom with 'ua q1_c1 Q1'.
42. Define formula/relation macro with 'def_r c1 ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )'.
43. Prove using inference rule with 'ir c1 PC2 add_cong q1_c1'.
44. Define formula/relation macro with 'def_r q1_c2 ( ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) ) ) ⇒ ( ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) )'.
45. Prove using axiom with 'ua q1_c2 Q1'.
46. Define formula/relation macro with 'def_r c2 ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 )'.
47. Prove using inference rule with 'ir c2 PC2 c1 q1_c2'.
48. Define formula/relation macro with 'def_r q1_az ( ∀ x ( x + 0 = x ) ) ⇒ ( 0 + 0 = 0 )'.
49. Prove using axiom with 'ua q1_az Q1'.
50. Define formula/relation macro with 'def_r az 0 + 0 = 0'.
51. Prove using inference rule with 'ir az PC2 add_zero q1_az'.
52. Define formula/relation macro with 'def_r q1_t1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
53. Prove using axiom with 'ua q1_t1 Q1'.
54. Define formula/relation macro with 'def_r t1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
55. Prove using inference rule with 'ir t1 PC2 trans_eq q1_t1'.
56. Define formula/relation macro with 'def_r q1_t2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
57. Prove using axiom with 'ua q1_t2 Q1'.
58. Define formula/relation macro with 'def_r t2 ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
59. Prove using inference rule with 'ir t2 PC2 t1 q1_t2'.
60. Define formula/relation macro with 'def_r q1_t3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 ) )'.
61. Prove using axiom with 'ua q1_t3 Q1'.
62. Define formula/relation macro with 'def_r t3 ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 )'.
63. Prove using inference rule with 'ir t3 PC2 t2 q1_t3'.
64. Define formula/relation macro with 'def_r q1_u1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
65. Prove using axiom with 'ua q1_u1 Q1'.
66. Define formula/relation macro with 'def_r u1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )'.
67. Prove using inference rule with 'ir u1 PC2 trans_eq q1_u1'.
68. Define formula/relation macro with 'def_r q1_u2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
69. Prove using axiom with 'ua q1_u2 Q1'.
70. Define formula/relation macro with 'def_r u2 ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )'.
71. Prove using inference rule with 'ir u2 PC2 u1 q1_u2'.
72. Define formula/relation macro with 'def_r q1_u3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0 )'.
73. Prove using axiom with 'ua q1_u3 Q1'.
74. Define formula/relation macro with 'def_r u3 ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0'.
75. Prove using inference rule with 'ir u3 PC2 u2 q1_u3'.
76. Define formula/relation macro with 'def_r step ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 )'.
77. Prove using inference rule with 'ir step PC2 sx c2 az t3 u3'.
78. Define formula/relation macro with 'def_r qr_in 0 = 0 ⇒ ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )'.
79. Prove using inference rule with 'ir qr_in PC2 step'.
80. Define formula/relation macro with 'def_r qr_all 0 = 0 ⇒ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )'.
81. Prove using inference rule with 'ir qr_all QR1 qr_in'.
82. Define formula/relation macro with 'def_r all_step ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )'.
83. Prove using inference rule with 'ir all_step PC2 z0 qr_all'.
84. Define formula/relation macro with 'def_r ind ( ( 0 ⋅ 0 = 0 ) ∧ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) ) ) ⇒ ∀ x ( 0 ⋅ x = 0 )'.
85. Prove using axiom with 'ua ind PA_ind'.
86. Define formula/relation macro with 'def_r goal ∀ x ( 0 ⋅ x = 0 )'.
87. Prove using inference rule with 'ir goal PC2 base all_step ind'.

## Walkthrough
```itp
def_r z0 0 = 0
ua z0 E1
def_r q1_bz ( ∀ x ( x ⋅ 0 = 0 ) ) ⇒ ( 0 ⋅ 0 = 0 )
ua q1_bz Q1
def_r base 0 ⋅ 0 = 0
ir base PC2 mul_zero q1_bz
def_r q1_s1 ( ∀ x ∀ y ( x ⋅ S y = ( x ⋅ y ) + x ) ) ⇒ ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )
ua q1_s1 Q1
def_r s1 ∀ y ( 0 ⋅ S y = ( 0 ⋅ y ) + 0 )
ir s1 PC2 mul_succ q1_s1
intro s1 x sx
def_r q1_c1 ( ∀ x ∀ y ( x = y ⇒ ( x + 0 ) = ( y + 0 ) ) ) ⇒ ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )
ua q1_c1 Q1
def_r c1 ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) )
ir c1 PC2 add_cong q1_c1
def_r q1_c2 ( ∀ y ( ( 0 ⋅ x ) = y ⇒ ( ( 0 ⋅ x ) + 0 ) = ( y + 0 ) ) ) ⇒ ( ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) )
ua q1_c2 Q1
def_r c2 ( 0 ⋅ x ) = 0 ⇒ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 )
ir c2 PC2 c1 q1_c2
def_r q1_az ( ∀ x ( x + 0 = x ) ) ⇒ ( 0 + 0 = 0 )
ua q1_az Q1
def_r az 0 + 0 = 0
ir az PC2 add_zero q1_az
def_r q1_t1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )
ua q1_t1 Q1
def_r t1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )
ir t1 PC2 trans_eq q1_t1
def_r q1_t2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )
ua q1_t2 Q1
def_r t2 ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )
ir t2 PC2 t1 q1_t2
def_r q1_t3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 ) )
ua q1_t3 Q1
def_r t3 ( ( 0 ⋅ S x ) = ( ( 0 ⋅ x ) + 0 ) ∧ ( ( 0 ⋅ x ) + 0 ) = ( 0 + 0 ) ) ⇒ ( 0 ⋅ S x ) = ( 0 + 0 )
ir t3 PC2 t2 q1_t3
def_r q1_u1 ( ∀ x ∀ y ∀ z ( ( x = y ∧ y = z ) ⇒ x = z ) ) ⇒ ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )
ua q1_u1 Q1
def_r u1 ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z )
ir u1 PC2 trans_eq q1_u1
def_r q1_u2 ( ∀ y ∀ z ( ( ( 0 ⋅ S x ) = y ∧ y = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )
ua q1_u2 Q1
def_r u2 ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z )
ir u2 PC2 u1 q1_u2
def_r q1_u3 ( ∀ z ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = z ) ⇒ ( 0 ⋅ S x ) = z ) ) ⇒ ( ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0 )
ua q1_u3 Q1
def_r u3 ( ( 0 ⋅ S x ) = ( 0 + 0 ) ∧ ( 0 + 0 ) = 0 ) ⇒ ( 0 ⋅ S x ) = 0
ir u3 PC2 u2 q1_u3
def_r step ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 )
ir step PC2 sx c2 az t3 u3
def_r qr_in 0 = 0 ⇒ ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )
ir qr_in PC2 step
def_r qr_all 0 = 0 ⇒ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )
ir qr_all QR1 qr_in
def_r all_step ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) )
ir all_step PC2 z0 qr_all
def_r ind ( ( 0 ⋅ 0 = 0 ) ∧ ∀ x ( ( 0 ⋅ x = 0 ) ⇒ ( 0 ⋅ S x = 0 ) ) ) ⇒ ∀ x ( 0 ⋅ x = 0 )
ua ind PA_ind
def_r goal ∀ x ( 0 ⋅ x = 0 )
ir goal PC2 base all_step ind
```
