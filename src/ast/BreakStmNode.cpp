//
// Created by CanhDo on 2026/12/20.
//

#include "ast/BreakStmNode.hpp"
#include <functional>
#include <iostream>
#include <string_view>

void BreakStmNode::dump(bool recursive) {
    std::cout << getName() << std::endl;
}

std::size_t BreakStmNode::getHash() const {
    return std::hash<std::string_view>{}(name);
}

bool BreakStmNode::isEqual(const Node &other) const {
    return dynamic_cast<const BreakStmNode *>(&other) != nullptr;
}

bool BreakStmNode::isShared() const {
    return true;
}

void BreakStmNode::info() {
    std::cout << getName() << ";";
}
