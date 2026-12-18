#include "itp_ast_ops/ast_ops.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace itp::ast_ops {

namespace {

bool isParenWrapper(const ast::InternalNode& node, const env::IEnvironmentReader& env) {
    if (node.children().size() != 3) return false;
    const auto* l = dynamic_cast<const ast::LeafNode*>(node.children()[0].get());
    const auto* r = dynamic_cast<const ast::LeafNode*>(node.children()[2].get());
    if (!l || !r) return false;
    return env.getSymbol(l->symbolId()).nickname == "(" &&
           env.getSymbol(r->symbolId()).nickname == ")";
}

bool isBinderNode(const ast::InternalNode& node, const env::IEnvironmentReader& env,
                  ast::SymbolId& outBoundVar) {
    if (node.children().size() != 3) return false;
    const auto* q = dynamic_cast<const ast::LeafNode*>(node.children()[0].get());
    const auto* v = dynamic_cast<const ast::LeafNode*>(node.children()[1].get());
    if (!q || !v) return false;
    const auto& sym = env.getSymbol(q->symbolId()).nickname;
    if (sym == "∀" || sym == "∃" || sym == "ε" || sym == "ι") {
        outBoundVar = v->symbolId();
        return true;
    }
    return false;
}

bool isVariableKind(ast::SymbolKind k) noexcept {
    return k == ast::SymbolKind::NaturalVariable || k == ast::SymbolKind::AssumedVariable;
}

} // namespace

// --- TreeMetrics ---

std::size_t TreeMetrics::subtreeSize(const ast::Node& root) {
    if (const auto* in = dynamic_cast<const ast::InternalNode*>(&root)) {
        std::size_t total = 1;
        for (const auto& ch : in->children()) {
            if (ch) total += subtreeSize(*ch);
        }
        return total;
    }
    if (const auto* sk = dynamic_cast<const ast::SkolemFunction*>(&root)) {
        std::size_t total = 1;
        for (const auto& arg : sk->args()) {
            if (arg) total += subtreeSize(*arg);
        }
        return total;
    }
    return 1;
}

std::size_t TreeMetrics::depth(const ast::Node& root) {
    if (const auto* in = dynamic_cast<const ast::InternalNode*>(&root)) {
        std::size_t maxD = 0;
        for (const auto& ch : in->children()) {
            if (ch) maxD = std::max(maxD, depth(*ch) + 1);
        }
        return maxD;
    }
    if (const auto* sk = dynamic_cast<const ast::SkolemFunction*>(&root)) {
        std::size_t maxD = 0;
        for (const auto& arg : sk->args()) {
            if (arg) maxD = std::max(maxD, depth(*arg) + 1);
        }
        return maxD;
    }
    return 0;
}

// --- AstComparator ---

const ast::Node* AstComparator::unwrapParensView(const ast::Node* node,
                                                 const env::IEnvironmentReader& env) {
    while (node) {
        const auto* in = dynamic_cast<const ast::InternalNode*>(node);
        if (!in || !isParenWrapper(*in, env)) break;
        node = in->children()[1].get();
    }
    return node;
}

bool AstComparator::equals(const ast::Node& a, const ast::Node& b,
                           const env::IEnvironmentReader& env, bool unwrapParens) {
    const ast::Node* pa = unwrapParens ? unwrapParensView(&a, env) : &a;
    const ast::Node* pb = unwrapParens ? unwrapParensView(&b, env) : &b;
    if (!pa || !pb) return pa == pb;

    if (const auto* la = dynamic_cast<const ast::LeafNode*>(pa)) {
        const auto* lb = dynamic_cast<const ast::LeafNode*>(pb);
        return lb && la->symbolId() == lb->symbolId();
    }
    if (const auto* ia = dynamic_cast<const ast::InternalNode*>(pa)) {
        const auto* ib = dynamic_cast<const ast::InternalNode*>(pb);
        if (!ib || ia->type() != ib->type() || ia->children().size() != ib->children().size()) {
            return false;
        }
        if (!unwrapParens && ia->ruleId() != ib->ruleId()) return false;
        for (std::size_t i = 0; i < ia->children().size(); ++i) {
            if (!equals(*ia->children()[i], *ib->children()[i], env, unwrapParens)) return false;
        }
        return true;
    }
    if (const auto* sa = dynamic_cast<const ast::SkolemFunction*>(pa)) {
        const auto* sb = dynamic_cast<const ast::SkolemFunction*>(pb);
        if (!sb || sa->ruleId() != sb->ruleId() || sa->args().size() != sb->args().size()) {
            return false;
        }
        for (std::size_t i = 0; i < sa->args().size(); ++i) {
            if (!equals(*sa->args()[i], *sb->args()[i], env, unwrapParens)) return false;
        }
        return true;
    }
    return false;
}

// --- TreePrinter ---

std::string TreePrinter::printPreorder(const ast::Node& root, const env::IEnvironmentReader& env) const {
    std::ostringstream out;
    int bracketDepth = 0;
    bool first = true;

    auto emit = [&](const std::string& tok, int colorIdx) {
        if (!first) out << ' ';
        first = false;
        out << formatter_.formatToken(tok, colorIdx);
    };

    auto walk = [&](auto& self, const ast::Node& node) -> void {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            const auto& name = env.getSymbol(lf->symbolId()).nickname;
            if (name == "(") {
                ++bracketDepth;
                emit(name, bracketDepth);
            } else if (name == ")") {
                emit(name, bracketDepth);
                if (bracketDepth > 0) --bracketDepth;
            } else {
                emit(name, bracketDepth);
            }
        } else if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            for (const auto& ch : in->children()) {
                if (ch) self(self, *ch);
            }
        } else if (const auto* sk = dynamic_cast<const ast::SkolemFunction*>(&node)) {
            emit("sk" + std::to_string(sk->ruleId()) + "(", bracketDepth + 1);
            for (std::size_t i = 0; i < sk->args().size(); ++i) {
                if (i > 0) emit(",", bracketDepth + 1);
                self(self, *sk->args()[i]);
            }
            emit(")", bracketDepth + 1);
        }
    };

    walk(walk, root);
    return out.str();
}

// --- TreeVisualizer (2D layout colored by heightFromLeaf) ---

std::string TreeVisualizer::renderTree2D(const ast::Node& root, const env::IEnvironmentReader& env) const {
    struct Layout {
        std::string label;
        int height{0};
        std::vector<Layout> children;
    };

    auto buildLayout = [&](auto& self, const ast::Node& node) -> Layout {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            return Layout{env.getSymbol(lf->symbolId()).nickname, 0, {}};
        }
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            Layout l;
            l.label = "R" + std::to_string(in->ruleId());
            int maxH = 0;
            for (const auto& ch : in->children()) {
                if (ch) {
                    auto cl = self(self, *ch);
                    maxH = std::max(maxH, cl.height + 1);
                    l.children.push_back(std::move(cl));
                }
            }
            l.height = maxH;
            return l;
        }
        if (const auto* sk = dynamic_cast<const ast::SkolemFunction*>(&node)) {
            Layout l;
            l.label = "sk" + std::to_string(sk->ruleId());
            int maxH = 0;
            for (const auto& arg : sk->args()) {
                if (arg) {
                    auto cl = self(self, *arg);
                    maxH = std::max(maxH, cl.height + 1);
                    l.children.push_back(std::move(cl));
                }
            }
            l.height = maxH;
            return l;
        }
        return Layout{"?", 0, {}};
    };

    std::ostringstream out;
    auto renderIndented = [&](auto& self, const Layout& l, const std::string& prefix, bool isLast) -> void {
        out << prefix << (isLast ? "└── " : "├── ")
            << formatter_.formatToken(l.label, l.height) << "\n";
        const std::string nextPrefix = prefix + (isLast ? "    " : "│   ");
        for (std::size_t i = 0; i < l.children.size(); ++i) {
            self(self, l.children[i], nextPrefix, i + 1 == l.children.size());
        }
    };

    const Layout tree = buildLayout(buildLayout, root);
    out << formatter_.formatToken(tree.label, tree.height) << "\n";
    for (std::size_t i = 0; i < tree.children.size(); ++i) {
        renderIndented(renderIndented, tree.children[i], "", i + 1 == tree.children.size());
    }
    return out.str();
}

// --- VariableAnalyzer ---

env::VariableSummary VariableAnalyzer::analyze(const ast::Node& root,
                                               const env::IEnvironmentReader& env,
                                               ast::SymbolId selfMacroId) {
    env::VariableSummary summary;
    std::unordered_map<ast::SymbolId, int> activeBinders;

    auto walk = [&](auto& self, const ast::Node& node) -> void {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            const auto sid = lf->symbolId();
            const auto& entry = env.getSymbol(sid);
            if (isVariableKind(entry.kind)) {
                const auto it = activeBinders.find(sid);
                if (it != activeBinders.end() && it->second > 0) {
                    summary.explicitBound.insert(sid);
                } else {
                    summary.explicitFree.insert(sid);
                }
            } else if (sid != selfMacroId) {
                if (const auto* sub = env.getVariableSummary(sid)) {
                    for (auto v : sub->explicitFree) summary.implicitFree.insert(v);
                    for (auto v : sub->implicitFree) summary.implicitFree.insert(v);
                    for (auto v : sub->explicitBound) summary.implicitBound.insert(v);
                    for (auto v : sub->implicitBound) summary.implicitBound.insert(v);
                }
            }
            return;
        }
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            ast::SymbolId boundVar = ast::INVALID_SYMBOL_ID;
            if (isBinderNode(*in, env, boundVar)) {
                summary.explicitBound.insert(boundVar);
                activeBinders[boundVar]++;
                self(self, *in->children()[2]);
                activeBinders[boundVar]--;
            } else {
                for (const auto& ch : in->children()) {
                    if (ch) self(self, *ch);
                }
            }
            return;
        }
        if (const auto* sk = dynamic_cast<const ast::SkolemFunction*>(&node)) {
            for (const auto& arg : sk->args()) {
                if (arg) self(self, *arg);
            }
        }
    };

    walk(walk, root);
    return summary;
}

// --- Substitutor ---

SubstResult Substitutor::substituteFreeVarWithTerm(const ast::Node& root,
                                                   ast::SymbolId targetVar,
                                                   const ast::Node& replacementTerm,
                                                   const env::IEnvironmentReader& env) {
    const auto rootSummary = VariableAnalyzer::analyze(root, env);
    if (rootSummary.implicitFree.count(targetVar) > 0) {
        throw std::runtime_error("Cannot substitute implicit variable without expanding definitions first");
    }
    const auto termSummary = VariableAnalyzer::analyze(replacementTerm, env);
    std::unordered_set<ast::SymbolId> termFree = termSummary.explicitFree;
    termFree.insert(termSummary.implicitFree.begin(), termSummary.implicitFree.end());

    std::unordered_map<ast::SymbolId, int> activeBinders;
    bool mayChange = false;

    auto cloneSubst = [&](auto& self, const ast::Node& node) -> std::unique_ptr<ast::Node> {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            if (lf->symbolId() == targetVar) {
                const auto it = activeBinders.find(targetVar);
                if (it == activeBinders.end() || it->second == 0) {
                    for (const auto tv : termFree) {
                        const auto bit = activeBinders.find(tv);
                        if (bit != activeBinders.end() && bit->second > 0) {
                            mayChange = true;
                            break;
                        }
                    }
                    return replacementTerm.copy();
                }
            }
            return lf->copy();
        }
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            ast::SymbolId boundVar = ast::INVALID_SYMBOL_ID;
            if (isBinderNode(*in, env, boundVar)) {
                std::vector<std::unique_ptr<ast::Node>> ch;
                ch.push_back(in->children()[0]->copy());
                ch.push_back(in->children()[1]->copy());
                activeBinders[boundVar]++;
                ch.push_back(self(self, *in->children()[2]));
                activeBinders[boundVar]--;
                return std::make_unique<ast::InternalNode>(in->ruleId(), in->type(), std::move(ch));
            }
            std::vector<std::unique_ptr<ast::Node>> ch;
            ch.reserve(in->children().size());
            for (const auto& c : in->children()) {
                ch.push_back(c ? self(self, *c) : nullptr);
            }
            return std::make_unique<ast::InternalNode>(in->ruleId(), in->type(), std::move(ch));
        }
        if (const auto* sk = dynamic_cast<const ast::SkolemFunction*>(&node)) {
            std::vector<std::unique_ptr<ast::Node>> args;
            args.reserve(sk->args().size());
            for (const auto& a : sk->args()) {
                args.push_back(a ? self(self, *a) : nullptr);
            }
            return std::make_unique<ast::SkolemFunction>(sk->ruleId(), std::move(args));
        }
        return nullptr;
    };

    auto resAst = cloneSubst(cloneSubst, root);
    return SubstResult{std::move(resAst), mayChange};
}

namespace {
enum class VarSubstMode { All, FreeOnly, BoundOnly };

SubstResult substituteVarImpl(const ast::Node& root, ast::SymbolId oldVar,
                              ast::SymbolId newVar, const env::IEnvironmentReader& env,
                              VarSubstMode mode) {
    const auto rootSummary = VariableAnalyzer::analyze(root, env);
    if (rootSummary.implicitFree.count(oldVar) > 0 || rootSummary.implicitBound.count(oldVar) > 0) {
        throw std::runtime_error("Cannot substitute implicit variable");
    }
    if (oldVar == newVar) {
        return SubstResult{root.copy(), false};
    }

    const bool newExistsFree =
        rootSummary.explicitFree.count(newVar) > 0 || rootSummary.implicitFree.count(newVar) > 0;
    bool mayChange = false;
    int oldBinderDepth = 0;
    int newBinderDepth = 0;

    auto walk = [&](auto& self, const ast::Node& node) -> std::unique_ptr<ast::Node> {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            if (lf->symbolId() == oldVar) {
                const bool isBound = oldBinderDepth > 0;
                const bool shouldSub =
                    (mode == VarSubstMode::All) ||
                    (mode == VarSubstMode::FreeOnly && !isBound) ||
                    (mode == VarSubstMode::BoundOnly && isBound);
                if (shouldSub) {
                    if (newBinderDepth > 0) mayChange = true;
                    if (!isBound && newExistsFree) mayChange = true;
                    return std::make_unique<ast::LeafNode>(lf->ruleId(), newVar);
                }
            }
            return lf->copy();
        }
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            ast::SymbolId boundVar = ast::INVALID_SYMBOL_ID;
            if (isBinderNode(*in, env, boundVar)) {
                std::vector<std::unique_ptr<ast::Node>> ch;
                ch.push_back(in->children()[0]->copy());
                const bool renameBinder =
                    (boundVar == oldVar) && (mode == VarSubstMode::All || mode == VarSubstMode::BoundOnly);
                if (renameBinder) {
                    const auto bodySummary = VariableAnalyzer::analyze(*in->children()[2], env);
                    if (bodySummary.explicitFree.count(newVar) > 0 ||
                        bodySummary.implicitFree.count(newVar) > 0) {
                        mayChange = true;
                    }
                    ch.push_back(std::make_unique<ast::LeafNode>(in->children()[1]->ruleId(), newVar));
                } else {
                    ch.push_back(in->children()[1]->copy());
                }

                if (boundVar == oldVar) ++oldBinderDepth;
                if (boundVar == newVar) ++newBinderDepth;
                ch.push_back(self(self, *in->children()[2]));
                if (boundVar == oldVar) --oldBinderDepth;
                if (boundVar == newVar) --newBinderDepth;
                return std::make_unique<ast::InternalNode>(in->ruleId(), in->type(), std::move(ch));
            }
            std::vector<std::unique_ptr<ast::Node>> ch;
            ch.reserve(in->children().size());
            for (const auto& c : in->children()) {
                ch.push_back(c ? self(self, *c) : nullptr);
            }
            return std::make_unique<ast::InternalNode>(in->ruleId(), in->type(), std::move(ch));
        }
        return node.copy();
    };

    auto res = walk(walk, root);
    return SubstResult{std::move(res), mayChange};
}
} // namespace

SubstResult Substitutor::substituteVarAll(const ast::Node& root, ast::SymbolId oldVar,
                                        ast::SymbolId newVar, const env::IEnvironmentReader& env) {
    return substituteVarImpl(root, oldVar, newVar, env, VarSubstMode::All);
}

SubstResult Substitutor::substituteVarFree(const ast::Node& root, ast::SymbolId oldVar,
                                         ast::SymbolId newVar, const env::IEnvironmentReader& env) {
    return substituteVarImpl(root, oldVar, newVar, env, VarSubstMode::FreeOnly);
}

SubstResult Substitutor::substituteVarBound(const ast::Node& root, ast::SymbolId oldVar,
                                          ast::SymbolId newVar, const env::IEnvironmentReader& env) {
    return substituteVarImpl(root, oldVar, newVar, env, VarSubstMode::BoundOnly);
}

void Substitutor::instantiatePlaceholders(
    std::unique_ptr<ast::Node>& macroAst,
    const std::unordered_map<ast::SymbolId, const ast::Node*>& bindings) {
    if (!macroAst) return;
    if (const auto* lf = dynamic_cast<const ast::LeafNode*>(macroAst.get())) {
        const auto it = bindings.find(lf->symbolId());
        if (it != bindings.end() && it->second != nullptr) {
            macroAst = it->second->copy();
        }
        return;
    }
    if (auto* in = dynamic_cast<ast::InternalNode*>(macroAst.get())) {
        for (auto& ch : in->mutableChildren()) {
            instantiatePlaceholders(ch, bindings);
        }
    }
}

// --- PropositionalAbstractor & TruthTableChecker ---

std::unique_ptr<ast::Node> PropositionalAbstractor::toPropositionalForm(
    const ast::Node& folFormula, const env::IEnvironmentReader& env) {
    std::vector<const ast::Node*> seenAtoms;
    std::vector<ast::SymbolId> atomPropIds;

    auto getOrAssignAtom = [&](const ast::Node& atom) -> std::unique_ptr<ast::Node> {
        for (std::size_t i = 0; i < seenAtoms.size(); ++i) {
            if (AstComparator::equals(*seenAtoms[i], atom, env, true)) {
                return std::make_unique<ast::LeafNode>(0, atomPropIds[i]);
            }
        }
        const auto propId = static_cast<ast::SymbolId>(100000 + seenAtoms.size());
        seenAtoms.push_back(&atom);
        atomPropIds.push_back(propId);
        return std::make_unique<ast::LeafNode>(0, propId);
    };

    auto abstract = [&](auto& self, const ast::Node& node) -> std::unique_ptr<ast::Node> {
        const auto* in = dynamic_cast<const ast::InternalNode*>(&node);
        if (!in) return getOrAssignAtom(node);

        if (isParenWrapper(*in, env)) {
            std::vector<std::unique_ptr<ast::Node>> ch;
            ch.push_back(in->children()[0]->copy());
            ch.push_back(self(self, *in->children()[1]));
            ch.push_back(in->children()[2]->copy());
            return std::make_unique<ast::InternalNode>(in->ruleId(), ast::InternalType::PropositionalFormula, std::move(ch));
        }

        // Unary negation ¬ F
        if (in->children().size() == 2) {
            if (const auto* op = dynamic_cast<const ast::LeafNode*>(in->children()[0].get())) {
                if (env.getSymbol(op->symbolId()).nickname == "¬") {
                    std::vector<std::unique_ptr<ast::Node>> ch;
                    ch.push_back(op->copy());
                    ch.push_back(self(self, *in->children()[1]));
                    return std::make_unique<ast::InternalNode>(in->ruleId(), ast::InternalType::PropositionalFormula, std::move(ch));
                }
            }
        }

        // Binary connectives ∧, ∨, ⇒, ⇔
        if (in->children().size() == 3) {
            if (const auto* op = dynamic_cast<const ast::LeafNode*>(in->children()[1].get())) {
                const auto& tok = env.getSymbol(op->symbolId()).nickname;
                if (tok == "∧" || tok == "∨" || tok == "⇒" || tok == "⇔") {
                    std::vector<std::unique_ptr<ast::Node>> ch;
                    ch.push_back(self(self, *in->children()[0]));
                    ch.push_back(op->copy());
                    ch.push_back(self(self, *in->children()[2]));
                    return std::make_unique<ast::InternalNode>(in->ruleId(), ast::InternalType::PropositionalFormula, std::move(ch));
                }
            }
        }

        // Top/Bottom
        if (in->children().size() == 1) {
            if (const auto* lf = dynamic_cast<const ast::LeafNode*>(in->children()[0].get())) {
                const auto& tok = env.getSymbol(lf->symbolId()).nickname;
                if (tok == "⊤" || tok == "⊥") {
                    std::vector<std::unique_ptr<ast::Node>> ch;
                    ch.push_back(lf->copy());
                    return std::make_unique<ast::InternalNode>(in->ruleId(), ast::InternalType::PropositionalFormula, std::move(ch));
                }
            }
        }

        // Quantified formulas & atomic relations become propositional atoms
        return getOrAssignAtom(node);
    };

    return abstract(abstract, folFormula);
}

bool TruthTableChecker::isTautology(const ast::Node& propFormula, const env::IEnvironmentReader& env) {
    std::vector<ast::SymbolId> vars;
    auto collectVars = [&](auto& self, const ast::Node& node) -> void {
        if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
            if (lf->symbolId() >= 100000) {
                if (std::find(vars.begin(), vars.end(), lf->symbolId()) == vars.end()) {
                    vars.push_back(lf->symbolId());
                }
            }
            return;
        }
        if (const auto* in = dynamic_cast<const ast::InternalNode*>(&node)) {
            for (const auto& ch : in->children()) {
                if (ch) self(self, *ch);
            }
        }
    };
    collectVars(collectVars, propFormula);

    if (vars.size() > 20) {
        throw std::runtime_error("Too many propositional variables for truth table (>20)");
    }

    const std::size_t rows = std::size_t{1} << vars.size();
    for (std::size_t mask = 0; mask < rows; ++mask) {
        auto eval = [&](auto& self, const ast::Node& node) -> bool {
            if (const auto* lf = dynamic_cast<const ast::LeafNode*>(&node)) {
                if (lf->symbolId() >= 100000) {
                    const auto idx = static_cast<std::size_t>(
                        std::find(vars.begin(), vars.end(), lf->symbolId()) - vars.begin());
                    return ((mask >> idx) & 1U) != 0;
                }
                const auto& tok = env.getSymbol(lf->symbolId()).nickname;
                if (tok == "⊤") return true;
                if (tok == "⊥") return false;
                return false;
            }
            const auto* in = dynamic_cast<const ast::InternalNode*>(&node);
            if (!in) return false;
            if (isParenWrapper(*in, env)) return self(self, *in->children()[1]);
            if (in->children().size() == 1) return self(self, *in->children()[0]);
            if (in->children().size() == 2) return !self(self, *in->children()[1]);
            if (in->children().size() == 3) {
                const bool l = self(self, *in->children()[0]);
                const bool r = self(self, *in->children()[2]);
                const auto& op = env.getSymbol(dynamic_cast<const ast::LeafNode*>(in->children()[1].get())->symbolId()).nickname;
                if (op == "∧") return l && r;
                if (op == "∨") return l || r;
                if (op == "⇒") return (!l) || r;
                if (op == "⇔") return l == r;
            }
            return false;
        };
        if (!eval(eval, propFormula)) return false;
    }
    return true;
}

} // namespace itp::ast_ops
