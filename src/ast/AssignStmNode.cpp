//
// Created by CanhDo on 2026/12/15.
//

#include "ast/AssignStmNode.hpp"
#include "utility/HashUtil.hpp"
#include <functional>
#include <iostream>

AssignStmNode::AssignStmNode(CVarExpNode *target, ExpNode *value) : target{target}, value{value} {
}

std::size_t AssignStmNode::getHash() const {
    return HashUtil::combinedHash(std::hash<CVarExpNode *>{}(target), std::hash<ExpNode *>{}(value));
}

bool AssignStmNode::isEqual(const Node &other) const {
    const auto *otherAssign = dynamic_cast<const AssignStmNode *>(&other);
    return otherAssign != nullptr && target == otherAssign->target && value == otherAssign->value;
}

bool AssignStmNode::isShared() const {
    return true;
}

CVarExpNode *AssignStmNode::getTarget() const {
    return target;
}

ExpNode *AssignStmNode::getValue() const {
    return value;
}

void AssignStmNode::dump(bool recursive) {
    info();
    std::cout << std::endl;
}

void AssignStmNode::info() {
    target->info();
    std::cout << " := ";
    value->info();
    std::cout << ";";
}
