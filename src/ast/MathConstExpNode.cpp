//
// Created by CanhDo on 2026/12/04.
//

#include "ast/MathConstExpNode.hpp"
#include "utility/HashUtil.hpp"
#include <cstring>
#include <functional>
#include <iostream>

MathConstExpNode::MathConstExpNode(MathConstType type) : type{type} {
}

MathConstType MathConstExpNode::getType() const {
    return type;
}

bool MathConstExpNode::fromName(const char *name, MathConstType &type) {
    for (int i = 0; i < 3; i++) {
        if (std::strcmp(name, mathConstNames[i]) == 0) {
            type = static_cast<MathConstType>(i);
            return true;
        }
    }
    return false;
}

std::size_t MathConstExpNode::getHash() const {
    return HashUtil::combinedHash(seed + 7, std::hash<int>{}(static_cast<int>(type)));
}

bool MathConstExpNode::isEqual(const Node &other) const {
    const auto *otherConst = dynamic_cast<const MathConstExpNode *>(&other);
    return otherConst != nullptr && type == otherConst->type;
}

void MathConstExpNode::dump(bool recursive) {
    std::cout << mathConstNames[static_cast<int>(type)] << std::endl;
}

void MathConstExpNode::info() {
    std::cout << mathConstNames[static_cast<int>(type)];
}
