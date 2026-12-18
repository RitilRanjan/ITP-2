#include "../src/Prover.h"
#include "../src/parser.h"
#include <cassert>
#include <iostream>

static void reset_all(){
    ast_table.clear();
    rule_to_symbol.clear();
    var_table.clear();
    symbol_table.clear();
    symbol_map.clear();
    pre_defined_map.clear();
    rule_table.clear();
    rule_map.clear();
    precompute();
}

static size_t add_sym(const string& name, stype t){
    size_t id = symbol_table.size();
    symbol_map[name] = id;
    symbol_table.emplace_back(name, t);
    return id;
}

static size_t add_var(const string& name, stype kind = stype::nv){
    size_t id = add_sym(name, kind);
    add_rule(pre_defined_map.at("V"), {id}, 0.0f);
    return id;
}

static size_t add_const(const string& name){
    size_t id = add_sym(name, stype::c);
    add_rule(pre_defined_map.at("U"), {id}, 0.0f);
    return id;
}

static size_t add_placeholder(const string& name, stype t, const string& lhs){
    size_t id = add_sym(name, t);
    add_rule(pre_defined_map.at(lhs), {id}, 0.0f);
    return id;
}

static size_t def_macro(const string& nick, const string& lhs, const string& sig, const string& def_str, stype kind){
    size_t id = add_sym(nick, kind);
    auto [sp, toks] = lexer(sig, symbol_table, true);
    (void)sp;
    size_t rid = add_rule(pre_defined_map.at(lhs), create_production_rule_RHS(toks), 0.0f);
    rule_to_symbol[rid] = id;
    ast_table[id] = parse_definition(def_str, pre_defined_map.at("P"));
    compute_var_summary(id);
    return id;
}

static size_t def_formula(const string& nick, const string& def_str){
    size_t id = add_sym(nick, stype::fo);
    add_rule(pre_defined_map.at("F"), {id}, 0.0f);
    ast_table[id] = parse_definition(def_str, pre_defined_map.at("P"));
    compute_var_summary(id);
    return id;
}

static void setup_zfc_env(){
    reset_all();
    add_var("x"); add_var("y"); add_var("z"); add_var("w");
    add_var("a"); add_var("b"); add_var("c"); add_var("d"); add_var("e"); add_var("u");
    add_var("A"); add_var("B"); add_var("C"); add_var("F"); add_var("I");
    add_var("P"); add_var("U"); add_var("X"); add_var("Y"); add_var("p");
    add_var("aw", stype::av);// assumed variable for QR negative tests

    add_placeholder("t1", stype::pt, "T");
    add_placeholder("t2", stype::pt, "T");

    add_const("k0");
    def_macro("fadd", "U", "t1 + t2", "t1", stype::fm);
    def_macro("M", "F", "M(t1)", "∀w (t1 ∈ w)", stype::rm);
}

static u_pn pf(const string& s){
    return parse_definition(s, pre_defined_map.at("F"));
}

static void test_equality_axioms(){
    setup_zfc_env();
    size_t f_id = pre_defined_map.at("F");

    // E1
    assert(check_axiom("E1", pf("x = x").get()));
    assert(check_axiom("E1", pf("((x + k0)) = (x + k0)").get()));
    assert(axiom_E1(pf("ε x (x ∈ A) = (ε x (x ∈ A))").get()));
    assert(!axiom_E1(pf("x = y").get()));
    assert(!axiom_E1(parse_definition("x + y", pre_defined_map.at("T")).get()));

    // E2 (n = 0, n = 1, n = 2, partial congruence, implicit & capture guards)
    assert(axiom_E2(pf("k0 = k0").get()));// n = 0
    assert(axiom_E2(pf("(x = y) ⇒ ((x + k0) = (y + k0))").get()));
    assert(axiom_E2(pf("((x = y) ∧ (a = b)) ⇒ ((x + a) = (y + b))").get()));
    assert(axiom_E2(pf("(x = y) ⇒ ((x + x) = (x + y))").get()));// partial replacement
    assert(!axiom_E2(pf("(x = y) ⇒ ((x + k0) = (z + k0))").get()));
    assert(!axiom_E2(pf("(k0 = y) ⇒ ((k0 + a) = (y + a))").get()));// constant cannot be xi

    // Implicit 0-ary term macro & capture inside ε binder
    def_macro("Dx", "U", "Dx", "x + a", stype::tm);
    assert(axiom_E2(pf("(x = y) ⇒ (Dx = (y + a))").get()));
    assert(!axiom_E2(pf("(x = z) ⇒ ((ε z (x ∈ z)) = (ε z (z ∈ z)))").get()));// capture by ε z!
    assert(!axiom_E2(pf("(x = z) ⇒ ((ε x (x = x)) = (ε x (z = x)))").get()));// bound x immutable!

    // E3 (n = 0, explicit + implicit formula congruence + parameterized macro binder capture)
    assert(axiom_E3(pf("(x ∈ A) ⇒ (x ∈ A)").get()));// n = 0
    assert(axiom_E3(pf("(x = y) ⇒ ((x ∈ A) ⇒ (y ∈ A))").get()));
    assert(axiom_E3(pf("((x = y) ∧ (A = B)) ⇒ ((x ∈ A) ⇒ (y ∈ B))").get()));

    def_formula("MemXA", "x ∈ A");
    def_formula("CapW", "∀w (x ∈ w)");
    assert(axiom_E3(pf("(x = y) ⇒ (MemXA ⇒ (y ∈ A))").get()));
    assert(axiom_E3(pf("(x = y) ⇒ (MemXA ⇒ MemXA)").get()));
    assert(axiom_E3(pf("(x = y) ⇒ (M(x) ⇒ M(y))").get()));
    assert(!axiom_E3(pf("(x = w) ⇒ (M(x) ⇒ M(w))").get()));// implicit binder w inside M!
    assert(!axiom_E3(pf("(x = w) ⇒ (CapW ⇒ (∀w (w ∈ w)))").get()));// implicit binder capture!
    assert(!axiom_E3(pf("(x = y) ⇒ ((∀x (x = x)) ⇒ (∀x (y = x)))").get()));
    (void)f_id;
    std::cout << "[PASS] test_equality_axioms\n";
}

static void test_quantifier_axioms(){
    setup_zfc_env();

    // Q1
    assert(axiom_Q1(pf("(∀x (x ∈ A)) ⇒ (y ∈ A)").get()));
    assert(axiom_Q1(pf("(∀x (x = x)) ⇒ ((y + k0) = (y + k0))").get()));
    assert(axiom_Q1(pf("(∀x ((x ∈ A) ∧ (∀x (x ∈ B)))) ⇒ ((y ∈ A) ∧ (∀x (x ∈ B)))").get()));// inner binder shadows
    assert(!axiom_Q1(pf("(∀x ((x ∈ A) ∧ (x ∈ B))) ⇒ ((y ∈ A) ∧ (z ∈ B))").get()));// inconsistent term
    assert(!axiom_Q1(pf("(∀x ((x ∈ A) ∨ ¬(x ∈ A))) ⇒ ((x ∈ A) ∨ ¬(y ∈ A))").get()));// partial subst unsound!
    assert(!axiom_Q1(pf("(∀x (∃y (x ∈ y))) ⇒ (∃y (y ∈ y))").get()));// capture by ∃y!
    assert(!axiom_Q1(pf("(∀x (∃w (x ∈ w))) ⇒ (∃w ((y + w) ∈ w))").get()));// w in t captured!
    assert(!axiom_Q1(pf("(∀x M(x)) ⇒ M(w)").get()));// implicit binder w inside M!

    // Implicit 0-ary macro D in Q1
    def_formula("Dxa", "x ∈ A");
    assert(axiom_Q1(pf("(∀x Dxa) ⇒ (y ∈ A)").get()));
    assert(!axiom_Q1(pf("(∀x (Dxa ∧ (x ∈ B))) ⇒ (Dxa ∧ (y ∈ B))").get()));// Dxa left unsubstituted for y != x

    // Q2
    assert(axiom_Q2(pf("(y ∈ A) ⇒ (∃x (x ∈ A))").get()));
    assert(axiom_Q2(pf("((k0 + y) = (k0 + y)) ⇒ (∃x (x = x))").get()));
    assert(!axiom_Q2(pf("(∀y (y ∈ y)) ⇒ (∃x (∀y (x ∈ y)))").get()));// capture by ∀y!
    assert(!axiom_Q2(pf("((x ∈ A) ∧ (y ∈ B)) ⇒ (∃x ((x ∈ A) ∧ (x ∈ B)))").get()));
    std::cout << "[PASS] test_quantifier_axioms\n";
}

static void test_inference_rules(){
    setup_zfc_env();
    size_t var_x = symbol_map.at("x"), var_y = symbol_map.at("y");

    // QR1: Φ ⇒ Ψ(y) ⊢ Φ ⇒ ∀x Ψ(x)
    u_pn q1_p = pf("(z ∈ A) ⇒ (y ∈ B)");
    u_pn q1_c = pf("(z ∈ A) ⇒ ∀x (x ∈ B)");
    assert(check_inference_rule("QR1", {q1_p.get()}, q1_c.get()));
    assert(!check_inference_rule("QR1", {q1_p.get()}, q1_c.get(), {var_y}));// y assumed in env!

    // Free y inside fixed antecedent Φ MUST fail QR1
    u_pn q1_bad_phi = pf("(y ∈ A) ⇒ (y ∈ B)");
    u_pn q1_bad_phi_c = pf("(y ∈ A) ⇒ ∀x (x ∈ B)");
    assert(!rule_QR1({q1_bad_phi.get()}, q1_bad_phi_c.get()));

    // Assumed variable (stype::av) cannot generalize under QR1 or QR2
    u_pn q1_av = pf("(z ∈ A) ⇒ (aw ∈ B)");
    assert(!rule_QR1({q1_av.get()}, q1_c.get()));

    // Free y already occurring in conclusion ∀x (x = y) MUST fail
    u_pn q1_yy = pf("(z ∈ A) ⇒ (y = y)");
    u_pn q1_c_xy = pf("(z ∈ A) ⇒ ∀x (x = y)");
    assert(!rule_QR1({q1_yy.get()}, q1_c_xy.get()));

    // Same-variable generalization succeeds if x not assumed and not free in Φ
    u_pn q1_xx = pf("(z ∈ A) ⇒ (x = x)");
    u_pn q1_c_ax = pf("(z ∈ A) ⇒ ∀x (x = x)");
    assert(rule_QR1({q1_xx.get()}, q1_c_ax.get()));
    assert(!rule_QR1({q1_xx.get()}, q1_c_ax.get(), {var_x}));

    // Compound term cannot replace x in QR1
    u_pn q1_comp = pf("(z ∈ A) ⇒ ((y + k0) ∈ B)");
    assert(!rule_QR1({q1_comp.get()}, q1_c.get()));

    // Vacuous generalization: allowed only if new bound var not free in Φ
    u_pn q1_vac = pf("(z ∈ A) ⇒ (y ∈ B)");
    u_pn q1_c_vac_ok = pf("(z ∈ A) ⇒ ∀x (y ∈ B)");
    u_pn q1_c_vac_bad = pf("(z ∈ A) ⇒ ∀z (y ∈ B)");
    assert(rule_QR1({q1_vac.get()}, q1_c_vac_ok.get()));
    assert(!rule_QR1({q1_vac.get()}, q1_c_vac_bad.get()));

    // QR2: Ψ(y) ⇒ Φ ⊢ (∃x Ψ(x)) ⇒ Φ
    u_pn q2_p = pf("(y ∈ B) ⇒ (z ∈ A)");
    u_pn q2_c = pf("(∃x (x ∈ B)) ⇒ (z ∈ A)");
    assert(check_inference_rule("QR2", {q2_p.get()}, q2_c.get()));
    assert(!check_inference_rule("QR2", {q2_p.get()}, q2_c.get(), {var_y}));

    u_pn q2_av = pf("(aw ∈ B) ⇒ (z ∈ A)");
    assert(!rule_QR2({q2_av.get()}, q2_c.get()));

    u_pn q2_bad_phi = pf("(y ∈ B) ⇒ (y ∈ A)");
    u_pn q2_bad_phi_c = pf("(∃x (x ∈ B)) ⇒ (y ∈ A)");
    assert(!rule_QR2({q2_bad_phi.get()}, q2_bad_phi_c.get()));

    u_pn q2_yy = pf("(y = y) ⇒ (z ∈ A)");
    u_pn q2_c_xy = pf("(∃x (x = y)) ⇒ (z ∈ A)");
    assert(!rule_QR2({q2_yy.get()}, q2_c_xy.get()));

    // Removed legacy QR rule must throw unknown rule
    bool qr_threw = false;
    try{check_inference_rule("QR", {q1_p.get()}, q1_c.get());}catch(...){qr_threw = true;}
    assert(qr_threw);

    // PC & PC2 (MP, contrapositive, 0-premise tautology, invalid inference)
    u_pn a_imp_b = pf("(x ∈ A) ⇒ (y ∈ B)");
    u_pn a_prem = pf("x ∈ A");
    u_pn b_conc = pf("y ∈ B");
    assert(check_inference_rule("PC", {a_imp_b.get(), a_prem.get()}, b_conc.get()));
    assert(check_inference_rule("PC2", {a_imp_b.get(), a_prem.get()}, b_conc.get()));
    assert(!check_inference_rule("PC", {a_imp_b.get(), b_conc.get()}, a_prem.get()));
    assert(!check_inference_rule("PC2", {a_imp_b.get(), b_conc.get()}, a_prem.get()));

    u_pn excluded_mid = pf("(∀x (x ∈ A)) ∨ (¬(∀x (x ∈ A)))");
    assert(rule_PC({}, excluded_mid.get()));
    assert(rule_PC2({}, excluded_mid.get()));
    std::cout << "[PASS] test_inference_rules\n";
}

static void test_zfc_axioms_1_to_6(){
    setup_zfc_env();

    // 1. Extensionality
    assert(check_axiom("extension", pf("(∀z (z ∈ x ⇔ z ∈ y)) ⇒ (x = y)").get()));
    assert(zfc_extension(pf("(B = A) ⇔ (∀u (u ∈ B ⇔ u ∈ A))").get()));
    assert(!zfc_extension(pf("(∀z (z ∈ x ⇒ z ∈ y)) ⇒ (x = y)").get()));
    assert(!zfc_extension(pf("(∀x (x ∈ x ⇔ x ∈ y)) ⇒ (x = y)").get()));

    // 2. Regularity
    assert(check_axiom("regularity", pf("(∃a (a ∈ x)) ⇒ (∃y ((y ∈ x) ∧ (∀z (z ∈ y ⇒ ¬(z ∈ x)))))").get()));
    assert(zfc_regularity(pf("(∃a (a ∈ x)) ⇒ (∃y ((y ∈ x) ∧ ¬(∃z ((z ∈ y) ∧ (z ∈ x)))))").get()));
    assert(zfc_regularity(pf("(¬∀b ¬(b ∈ A)) ⇒ (∃B ((∀c ¬((c ∈ A) ∧ (c ∈ B))) ∧ (B ∈ A)))").get()));
    assert(!zfc_regularity(pf("(∃a (a ∈ x)) ⇒ (∀y ((y ∈ x) ⇒ ¬(∃z ((z ∈ y) ∧ (z ∈ x)))))").get()));
    assert(!zfc_regularity(pf("(∃a (a ∈ x)) ⇒ (∃y ((y ∈ x) ∧ ¬(∃y ((y ∈ y) ∧ (y ∈ x)))))").get()));

    // 3. Specification
    assert(check_axiom("specification", pf("∃B ∀x ((x ∈ B) ⇔ ((x ∈ A) ∧ ¬(x ∈ x)))").get()));
    assert(zfc_specification(pf("∃B ∀x (((x ∈ p) ∧ (x ∈ A)) ⇔ (x ∈ B))").get()));
    assert(!zfc_specification(pf("∃B ∀x ((x ∈ B) ⇔ ((x ∈ A) ∧ ¬(x ∈ B)))").get()));// B free!
    def_formula("HasB", "x ∈ B");
    assert(!zfc_specification(pf("∃B ∀x ((x ∈ B) ⇔ ((x ∈ A) ∧ HasB))").get()));// B implicit free!
    assert(!zfc_specification(pf("∃A ∀x ((x ∈ A) ⇔ ((x ∈ A) ∧ ⊤))").get()));

    // 4. Pairing
    assert(check_axiom("pairing", pf("∃z ((x ∈ z) ∧ (y ∈ z))").get()));
    assert(zfc_pairing(pf("∃z ∀w ((w ∈ z) ⇔ ((w = x) ∨ (w = y)))").get()));
    assert(!zfc_pairing(pf("∃z ((x ∈ z) ∨ (y ∈ z))").get()));
    assert(!zfc_pairing(pf("∃z ∀w ((w ∈ z) ⇔ ((w = x) ∧ (w = y)))").get()));

    // 5. Union
    assert(check_axiom("union", pf("∃U ∀x ((x ∈ U) ⇔ (∃Y ((Y ∈ F) ∧ (x ∈ Y))))").get()));
    assert(zfc_union(pf("∃U ∀Y ∀x (((Y ∈ F) ∧ (x ∈ Y)) ⇒ (x ∈ U))").get()));
    assert(zfc_union(pf("∃U ∀Y ((Y ∈ F) ⇒ ∀x ((x ∈ Y) ⇒ (x ∈ U)))").get()));
    assert(!zfc_union(pf("∃U ∀x ((x ∈ U) ⇔ (∀Y ((Y ∈ F) ⇒ (x ∈ Y))))").get()));
    assert(!zfc_union(pf("∃U ∀x ((x ∈ U) ⇔ (∃Y ((x ∈ F) ∧ (x ∈ Y))))").get()));

    // 6. Power Set
    assert(check_axiom("power", pf("∃P ∀Y ((Y ∈ P) ⇔ (∀z ((z ∈ Y) ⇒ (z ∈ X))))").get()));
    assert(zfc_power(pf("∃P ∀Y ((∀z ((z ∈ Y) ⇒ (z ∈ X))) ⇒ (Y ∈ P))").get()));
    assert(!zfc_power(pf("∃P ∀Y ((Y ∈ P) ⇔ (∀z ((z ∈ X) ⇒ (z ∈ Y))))").get()));
    assert(!zfc_power(pf("∃X ∀Y ((Y ∈ X) ⇔ (∀z ((z ∈ Y) ⇒ (z ∈ X))))").get()));
    std::cout << "[PASS] test_zfc_axioms_1_to_6\n";
}

static void test_zfc_axioms_7_to_9(){
    setup_zfc_env();

    // 7. Infinity (von Neumann + Zermelo singleton + Kunen empty form)
    assert(check_axiom("infinity", pf(
        "∃I ((∃e ((e ∈ I) ∧ (∀z ¬(z ∈ e)))) ∧ (∀x ((x ∈ I) ⇒ (∃y ((y ∈ I) ∧ (∀w ((w ∈ y) ⇔ ((w ∈ x) ∨ (w = x)))))))))"
    ).get()));
    assert(zfc_infinity(pf(
        "∃I ((∃e ((¬∃z (z ∈ e)) ∧ (e ∈ I))) ∧ (∀x ((x ∈ I) ⇒ (∃y ((y ∈ I) ∧ (∀w ((w ∈ y) ⇔ (w = x))))))))"
    ).get()));
    assert(!zfc_infinity(pf(
        "∃I ((∃e ((e ∈ I) ∧ (∀z ¬(z ∈ e)))) ∧ (∀x ((x ∈ I) ⇒ (∃y ((y ∈ I) ∧ (∀w ((w ∈ y) ⇔ (w ∈ x))))))))"
    ).get()));// finite model satisfies y = x

    // 8. Replacement (Form A1, Form B1, Form B2, alpha-renamed, B-free negative, capture negative)
    assert(check_axiom("replacement", pf(
        "(∀x ((x ∈ A) ⇒ (∃y ((y ∈ x) ∧ (∀z ((z ∈ x) ⇒ (z = y))))))) ⇒ (∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ (y ∈ x)))))"
    ).get()));
    assert(zfc_replacement(pf(
        "(∀x ∀y ∀z (((x ∈ A) ∧ ((y ∈ x) ∧ (z ∈ x))) ⇒ (y = z))) ⇒ (∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ (y ∈ x)))))"
    ).get()));
    assert(zfc_replacement(pf(
        "(∀a ∀b ∀c ((((a ∈ p) ∧ (b ∈ p)) ∧ ((a ∈ p) ∧ (c ∈ p))) ⇒ (b = c))) ⇒ ∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ ((x ∈ p) ∧ (y ∈ p)))))"
    ).get()));
    assert(!zfc_replacement(pf(
        "(∀a ∀b ∀c (((a ∈ p) ∧ (b ∈ p) ∧ (c ∈ p)) ⇒ (b = c))) ⇒ ∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ ((x ∈ p) ∧ (y ∈ p)))))"
    ).get()));
    // Note: Wait - check non-empty/alpha replacement with free var merge / B free!
    assert(!zfc_replacement(pf(
        "(∀x ∀y ∀z (((x ∈ A) ∧ ((y ∈ B) ∧ (z ∈ B))) ⇒ (y = z))) ⇒ (∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ (y ∈ B)))))"
    ).get()));// B free in phi!
    assert(!zfc_replacement(pf(
        "(∀x ∀y ∀z (((x ∈ A) ∧ ((y ∈ z) ∧ (z ∈ z))) ⇒ (y = z))) ⇒ (∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ (y ∈ z)))))"
    ).get()));// z captured by ∀z when renaming y -> z!
    assert(!zfc_replacement(pf(
        "(∀x ∀y ∀z (((x ∈ A) ∧ ((y ∈ x) ∧ (z ∈ x))) ⇒ (y = z))) ⇒ (∃B ∀y ((y ∈ B) ⇔ (∃x ((x ∈ A) ∧ (x ∈ y)))))"
    ).get()));// mismatched phi!

    // 9. Choice (Zermelo disjoint choice set + optional C ⊆ ⋃F + contrapositive disjoint)
    assert(check_axiom("choice", pf(
        "((∀X ((X ∈ F) ⇒ (∃x (x ∈ X)))) ∧ (∀X ∀Y (((X ∈ F) ∧ (Y ∈ F) ∧ ¬(X = Y)) ⇒ ¬(∃z ((z ∈ X) ∧ (z ∈ Y)))))) ⇒ "
        "(∃C ∀X ((X ∈ F) ⇒ (∃c (((c ∈ X) ∧ (c ∈ C)) ∧ (∀d (((d ∈ X) ∧ (d ∈ C)) ⇒ (d = c)))))))"
    ).get()));
    assert(zfc_choice(pf(
        "((∀X ∀Y (((X ∈ F) ∧ (Y ∈ F) ∧ (∃z ((z ∈ X) ∧ (z ∈ Y)))) ⇒ (X = Y))) ∧ (∀X ((X ∈ F) ⇒ (∃x (x ∈ X))))) ⇒ "
        "(∃C ((∀X ((X ∈ F) ⇒ (∃c ∀d (((d ∈ X) ∧ (d ∈ C)) ⇔ (d = c))))) ∧ (∀u ((u ∈ C) ⇒ (∃X ((X ∈ F) ∧ (u ∈ X)))))))"
    ).get()));
    // Negative: missing uniqueness in ∃!c (C = ⋃F satisfies without AC!)
    assert(!zfc_choice(pf(
        "((∀X ((X ∈ F) ⇒ (∃x (x ∈ X)))) ∧ (∀X ∀Y (((X ∈ F) ∧ (Y ∈ F) ∧ ¬(X = Y)) ⇒ ¬(∃z ((z ∈ X) ∧ (z ∈ Y)))))) ⇒ "
        "(∃C ∀X ((X ∈ F) ⇒ (∃c ((c ∈ X) ∧ (c ∈ C)))))"
    ).get()));

    // Check unknown axiom / rule throws
    bool threw = false;
    try{ check_axiom("not_an_axiom", pf("x = x").get()); }catch(const runtime_error&){ threw = true; }
    assert(threw);
    threw = false;
    try{ check_inference_rule("bad_rule", {}, pf("x = x").get()); }catch(const runtime_error&){ threw = true; }
    assert(threw);

    assert(matches_any_axiom(pf("x = x").get()));
    assert(!matches_any_axiom(pf("x = y").get()));
    std::cout << "[PASS] test_zfc_axioms_7_to_9\n";
}

int main(){
    test_equality_axioms();
    test_quantifier_axioms();
    test_inference_rules();
    test_zfc_axioms_1_to_6();
    test_zfc_axioms_7_to_9();
    std::cout << "All Prover tests passed!\n";
    return 0;
}
