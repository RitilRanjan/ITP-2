#pragma once

#include "itp_ast/types.hpp"
#include <memory>
#include <vector>

namespace itp::ast {

class InternalNode;
class LeafNode;
class SkolemFunction;

/// Visitor interface for decoupled AST operations (printing, analysis, substitution).
class INodeVisitor {
public:
    virtual ~INodeVisitor() = default;
    virtual void visitInternal(const InternalNode& node) = 0;
    virtual void visitLeaf(const LeafNode& node) = 0;
    virtual void visitSkolemFunction(const SkolemFunction& node) = 0;
};

/// Base class for all unified parse-tree / AST nodes.
class Node {
public:
    explicit Node(RuleId ruleId) noexcept : ruleId_(ruleId) {}
    virtual ~Node() = default;

    RuleId ruleId() const noexcept { return ruleId_; }
    void setRuleId(RuleId id) noexcept { ruleId_ = id; }

    virtual void accept(INodeVisitor& visitor) const = 0;
    virtual std::unique_ptr<Node> copy() const = 0;

    /// Total ordering: compares ruleId first, then node kind and children/symbolId.
    bool operator<(const Node& other) const noexcept;

protected:
    virtual int kindRank() const noexcept = 0;
    virtual bool lessThanSameKind(const Node& other) const noexcept = 0;

private:
    RuleId ruleId_;
};

/// Non-leaf parse-tree node holding child subtrees and an InternalType.
class InternalNode final : public Node {
public:
    InternalNode(RuleId ruleId, InternalType type, std::vector<std::unique_ptr<Node>> children = {})
        : Node(ruleId), type_(type), children_(std::move(children)) {}

    InternalType type() const noexcept { return type_; }
    const std::vector<std::unique_ptr<Node>>& children() const noexcept { return children_; }
    std::vector<std::unique_ptr<Node>>& mutableChildren() noexcept { return children_; }

    void accept(INodeVisitor& visitor) const override { visitor.visitInternal(*this); }
    std::unique_ptr<Node> copy() const override;

protected:
    int kindRank() const noexcept override { return 0; }
    bool lessThanSameKind(const Node& other) const noexcept override;

private:
    InternalType type_;
    std::vector<std::unique_ptr<Node>> children_;
};

/// Intermediate base for LeafNode and SkolemFunction.
class Skolem : public Node {
public:
    using Node::Node;
};

/// Terminal/identifier node; SymbolKind is inferred from GlobalSymbolTable via symbolId.
class LeafNode final : public Skolem {
public:
    LeafNode(RuleId ruleId, SymbolId symbolId) noexcept
        : Skolem(ruleId), symbolId_(symbolId) {}

    SymbolId symbolId() const noexcept { return symbolId_; }

    void accept(INodeVisitor& visitor) const override { visitor.visitLeaf(*this); }
    std::unique_ptr<Node> copy() const override;

protected:
    int kindRank() const noexcept override { return 1; }
    bool lessThanSameKind(const Node& other) const noexcept override;

private:
    SymbolId symbolId_;
};

/// Auto-generated Skolem function node; inherited ruleId serves as its Skolem function ID.
class SkolemFunction final : public Skolem {
public:
    SkolemFunction(RuleId skolemId, std::vector<std::unique_ptr<Node>> args = {})
        : Skolem(skolemId), args_(std::move(args)) {}

    const std::vector<std::unique_ptr<Node>>& args() const noexcept { return args_; }
    std::vector<std::unique_ptr<Node>>& mutableArgs() noexcept { return args_; }

    void accept(INodeVisitor& visitor) const override { visitor.visitSkolemFunction(*this); }
    std::unique_ptr<Node> copy() const override;

protected:
    int kindRank() const noexcept override { return 2; }
    bool lessThanSameKind(const Node& other) const noexcept override;

private:
    std::vector<std::unique_ptr<Node>> args_;
};

} // namespace itp::ast
