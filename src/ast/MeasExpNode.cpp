//
// Created by CanhDo on 2024/11/20.
//

#include "ast/MeasExpNode.hpp"
#include "core/Token.hpp"
#include "utility/HashUtil.hpp"
#include <iostream>

MeasExpNode::MeasExpNode(QVarExpNode *qubit) : qubit{qubit} {
}

std::size_t MeasExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed, std::hash<QVarExpNode *>{}(qubit));
    return hash;
}

bool MeasExpNode::isEqual(const Node &other) const {
    const auto *otherMeas = dynamic_cast<const MeasExpNode *>(&other);
    if (otherMeas == nullptr || qubit != otherMeas->qubit)
        return false;
    return true;
}

QVarExpNode *MeasExpNode::getQubit() const {
    return qubit;
}

void MeasExpNode::dump(bool recursive) {
    info();
    std::cout << std::endl;
}

void MeasExpNode::info() {
    std::cout << "M[";
    qubit->info();
    std::cout << "]";
}
