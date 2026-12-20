//
// Created by CanhDo on 2026/12/20.
//

#include "ast/ContinueStmNode.hpp"
#include <functional>
#include <iostream>
#include <string_view>

void ContinueStmNode::dump(bool recursive) {
    std::cout << getName() << std::endl;
}

std::size_t ContinueStmNode::getHash() const {
    return std::hash<std::string_view>{}(name);
}

bool ContinueStmNode::isEqual(const Node &other) const {
    return dynamic_cast<const ContinueStmNode *>(&other) != nullptr;
}

bool ContinueStmNode::isShared() const {
    return true;
}

void ContinueStmNode::info() {
    std::cout << getName() << ";";
}
