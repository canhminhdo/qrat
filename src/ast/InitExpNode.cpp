//
// Created by CanhDo on 2024/12/22.
//

#include "ast/InitExpNode.hpp"
#include "core/Token.hpp"
#include "utility/HashUtil.hpp"
#include <iostream>

InitExpNode::InitExpNode(QVarExpNode *var) : var{var} {
}

size_t InitExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed, std::hash<const char *>{}(getName()));
    hash = HashUtil::combinedHash(hash, std::hash<QVarExpNode *>{}(var));
    return hash;
}

QVarExpNode *InitExpNode::getVar() const {
    return var;
}

bool InitExpNode::isEqual(const Node &other) const {
    const auto *otherInit = dynamic_cast<const InitExpNode *>(&other);
    if (otherInit == nullptr || var != otherInit->var)
        return false;
    return true;
}

void InitExpNode::dump(bool recursive) {
    info();
}

void InitExpNode::info() {
    std::cout << name << "[";
    var->info();
    std::cout << "]";
}
