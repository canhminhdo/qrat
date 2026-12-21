//
// Created by CanhDo on 2024/12/22.
//

#include "ast/PropExpNode.hpp"
#include "core/Token.hpp"
#include "utility/HashUtil.hpp"
#include <iostream>

PropExpNode::PropExpNode(QVarExpNode *var, ExpNode *expr) : expr{expr} {
    vars.push_back(var);
}

PropExpNode::PropExpNode(QVarExpNode *var1, QVarExpNode *var2, ExpNode *expr) : expr{expr}{
    vars.push_back(var1);
    vars.push_back(var2);
}

bool PropExpNode::isEqual(const Node &other) const {
    const auto *otherProp = dynamic_cast<const PropExpNode *>(&other);
    if (otherProp == nullptr || vars.size() != otherProp->vars.size() || !expr->isEqual(*otherProp->expr))
        return false;
    for (int i = 0; i < vars.size(); i++) {
        if (vars[i] != otherProp->vars[i])
            return false;
    }
    return true;
}

const std::vector<QVarExpNode *> &PropExpNode::getVars() const {
    return vars;
}

ExpNode *PropExpNode::getExpr() const {
    return expr;
}

size_t PropExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed, std::hash<ExpNode *>{}(expr));
    for (auto var: vars) {
        hash = HashUtil::combinedHash(hash, std::hash<QVarExpNode *>{}(var));
    }
    return hash;
}

void PropExpNode::dump(bool recursive) {
    std::cout << "P(";
    for (auto *var: vars) {
        var->info();
        std::cout << ", ";
    }
    expr->dump();
    std::cout << ")\n";
}

void PropExpNode::info() {
    std::cout << "P(";
    for (auto *var: vars) {
        var->info();
        std::cout << ", ";
    }
    expr->info();
    std::cout << ")";
}
