#include "itp_ast/node.hpp"
#include "itp_env/environment_stack.hpp"
#include <cassert>
#include <iostream>
#include <memory>

using namespace itp::ast;
using namespace itp::env;

static void testAstCopyAndOrdering() {
    auto l1 = std::make_unique<LeafNode>(0, 10);
    auto l2 = std::make_unique<LeafNode>(0, 11);
    assert(*l1 < *l2);

    std::vector<std::unique_ptr<Node>> ch;
    ch.push_back(l1->copy());
    ch.push_back(l2->copy());
    auto internal = std::make_unique<InternalNode>(1, InternalType::FirstOrderFormula, std::move(ch));
    auto cloned = internal->copy();
    assert(!(*internal < *cloned) && !(*cloned < *internal));

    std::vector<std::unique_ptr<Node>> skArgs;
    skArgs.push_back(l1->copy());
    auto sk = std::make_unique<SkolemFunction>(99, std::move(skArgs));
    assert(sk->ruleId() == 99);
    assert(sk->args().size() == 1);
}

static void testEnvironmentAndRollback() {
    EnvironmentStack stack;
    assert(stack.depth() == 1);
    assert(stack.activeFrame().isRoot);
    assert(!stack.getTargetFormulaId().has_value());

    // Predefined non-terminals P,T,U,V,F,PF are at 0..5 and excluded from nicknameToId
    assert(!stack.lookupSymbol("T").has_value());
    assert(stack.getSymbol(predefined_nt::T).nickname == "T");

    // User can name a variable "T" without colliding with non-terminal T
    const auto varT = stack.symbols().insert(SymbolEntry{"T", SymbolKind::NaturalVariable, std::nullopt});
    assert(stack.lookupSymbol("T").value() == varT);

    // Predefined rules exist for P, T, F, PF
    assert(stack.grammarReader().findRulesByLhs(predefined_nt::P).size() == 3);
    assert(stack.grammarReader().findRulesByLhs(predefined_nt::T).size() == 5);

    // Priority update & clash check
    const auto r1 = stack.grammar().insert(ProductionRule{predefined_nt::U, {varT}, 0.0f});
    const auto r2 = stack.grammar().insert(ProductionRule{predefined_nt::U, {varT}, 1.5f});
    stack.grammar().updatePriority(r1, 2.5f);
    assert(stack.grammarReader().getRule(r1).priority == 2.5f);

    bool threw = false;
    try {
        stack.grammar().updatePriority(r2, 2.5f);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);

    // Sub-environment push, cascade pop, and rollback
    const auto goal1 = stack.symbols().insert(SymbolEntry{"g1", SymbolKind::Formula, std::nullopt});
    const auto goal2 = stack.symbols().insert(SymbolEntry{"g2", SymbolKind::Formula, std::nullopt});
    stack.pushSubEnvironment(goal1, goal1);
    stack.pushSubEnvironment(goal2, goal1);
    assert(stack.depth() == 3);

    const auto tempVar = stack.symbols().insert(SymbolEntry{"tmp", SymbolKind::AssumedVariable, std::nullopt});
    assert(stack.lookupSymbol("tmp").value() == tempVar);

    // Proving goal2 pops frame 2, marks goal1 proven in frame 1, which cascade-pops frame 1!
    const auto popped = stack.markProvenAndCascade(goal2);
    assert(popped == 2);
    assert(stack.depth() == 1);
    assert(stack.isFormulaProven(goal1));
    assert(!stack.lookupSymbol("tmp").has_value());
}

int main() {
    testAstCopyAndOrdering();
    testEnvironmentAndRollback();
    std::cout << "Phase 1 tests passed!\n";
    return 0;
}
