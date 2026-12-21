//
// Created by CanhDo on 2026/12/20.
//

#include "ast/QVarExpNode.hpp"
#include "ast/NumExpNode.hpp"
#include "core/Token.hpp"
#include "utility/HashUtil.hpp"
#include <cassert>
#include <functional>
#include <iostream>

QVarExpNode::QVarExpNode(VarSymbol *var, ExpNode *index) : var{var}, index{index} {
}

std::size_t QVarExpNode::getHash() const {
    // keeps q apart from a classical variable reference CVarExpNode with the same symbol and index
    auto hash = HashUtil::combinedHash(seed + 13, std::hash<VarSymbol *>{}(var));
    return HashUtil::combinedHash(hash, std::hash<ExpNode *>{}(index));
}

bool QVarExpNode::isEqual(const Node &other) const {
    const auto *otherVar = dynamic_cast<const QVarExpNode *>(&other);
    return otherVar != nullptr && var == otherVar->var && index == otherVar->index;
}

VarSymbol *QVarExpNode::getVar() const {
    return var;
}

ExpNode *QVarExpNode::getIndex() const {
    return index;
}

bool QVarExpNode::isConstant() const {
    if (index == nullptr) {
        return true;
    }
    auto *num = dynamic_cast<NumExpNode *>(index);
    return num != nullptr && num->getType() == NumType::INT;
}

int QVarExpNode::constIndex() const {
    assert(isConstant());
    if (index == nullptr) {
        return 0;
    }
    return static_cast<NumExpNode *>(index)->getIntVal();
}

void QVarExpNode::dump(bool recursive) {
    info();
    std::cout << std::endl;
}

void QVarExpNode::info() {
    std::cout << Token::name(var->getName());
    if (index != nullptr) {
        std::cout << "[";
        index->info();
        std::cout << "]";
    }
}
