#include "itp_ast/node.hpp"
#include <algorithm>

namespace itp::ast {

bool Node::operator<(const Node& other) const noexcept {
    if (ruleId_ != other.ruleId_) {
        return ruleId_ < other.ruleId_;
    }
    if (kindRank() != other.kindRank()) {
        return kindRank() < other.kindRank();
    }
    return lessThanSameKind(other);
}

std::unique_ptr<Node> InternalNode::copy() const {
    std::vector<std::unique_ptr<Node>> clonedChildren;
    clonedChildren.reserve(children_.size());
    for (const auto& ch : children_) {
        clonedChildren.push_back(ch ? ch->copy() : nullptr);
    }
    return std::make_unique<InternalNode>(ruleId(), type_, std::move(clonedChildren));
}

bool InternalNode::lessThanSameKind(const Node& other) const noexcept {
    const auto& rhs = static_cast<const InternalNode&>(other);
    if (type_ != rhs.type_) {
        return static_cast<int>(type_) < static_cast<int>(rhs.type_);
    }
    const std::size_t n = std::min(children_.size(), rhs.children_.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (*children_[i] < *rhs.children_[i]) return true;
        if (*rhs.children_[i] < *children_[i]) return false;
    }
    return children_.size() < rhs.children_.size();
}

std::unique_ptr<Node> LeafNode::copy() const {
    return std::make_unique<LeafNode>(ruleId(), symbolId_);
}

bool LeafNode::lessThanSameKind(const Node& other) const noexcept {
    const auto& rhs = static_cast<const LeafNode&>(other);
    return symbolId_ < rhs.symbolId_;
}

std::unique_ptr<Node> SkolemFunction::copy() const {
    std::vector<std::unique_ptr<Node>> clonedArgs;
    clonedArgs.reserve(args_.size());
    for (const auto& arg : args_) {
        clonedArgs.push_back(arg ? arg->copy() : nullptr);
    }
    return std::make_unique<SkolemFunction>(ruleId(), std::move(clonedArgs));
}

bool SkolemFunction::lessThanSameKind(const Node& other) const noexcept {
    const auto& rhs = static_cast<const SkolemFunction&>(other);
    const std::size_t n = std::min(args_.size(), rhs.args_.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (*args_[i] < *rhs.args_[i]) return true;
        if (*rhs.args_[i] < *args_[i]) return false;
    }
    return args_.size() < rhs.args_.size();
}

} // namespace itp::ast
