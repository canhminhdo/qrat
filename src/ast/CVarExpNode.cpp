//
// Created by CanhDo on 2026/12/15.
//

#include "ast/CVarExpNode.hpp"
#include "core/Token.hpp"
#include "utility/HashUtil.hpp"
#include <functional>
#include <iostream>

CVarExpNode::CVarExpNode(VarSymbol *var, ExpNode *index) : var{var}, index{index} {
}

std::size_t CVarExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed, std::hash<VarSymbol *>{}(var));
    return HashUtil::combinedHash(hash, std::hash<ExpNode *>{}(index));
}

bool CVarExpNode::isEqual(const Node &other) const {
    const auto *otherVar = dynamic_cast<const CVarExpNode *>(&other);
    return otherVar != nullptr && var == otherVar->var && index == otherVar->index;
}

VarSymbol *CVarExpNode::getVar() const {
    return var;
}

ExpNode *CVarExpNode::getIndex() const {
    return index;
}

void CVarExpNode::dump(bool recursive) {
    info();
    std::cout << std::endl;
}

void CVarExpNode::info() {
    std::cout << Token::name(var->getName());
    if (index != nullptr) {
        std::cout << "[";
        index->info();
        std::cout << "]";
    }
}
