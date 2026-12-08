//
// Created by CanhDo on 2026/12/04.
//

#include "ast/ProductKetExpNode.hpp"
#include "utility/HashUtil.hpp"
#include <functional>
#include <iostream>
#include <utility>

ProductKetExpNode::ProductKetExpNode(std::string bits) : bits{std::move(bits)} {
}

const std::string &ProductKetExpNode::getBits() const {
    return bits;
}

bool ProductKetExpNode::isComputational() const {
    return bits.find_first_not_of("01") == std::string::npos;
}

std::size_t ProductKetExpNode::getHash() const {
    return HashUtil::combinedHash(seed, std::hash<std::string>{}(bits));
}

bool ProductKetExpNode::isEqual(const Node &other) const {
    const auto *otherKet = dynamic_cast<const ProductKetExpNode *>(&other);
    return otherKet != nullptr && bits == otherKet->bits;
}

void ProductKetExpNode::dump(bool recursive) {
    std::cout << "|" << bits << ">" << std::endl;
}

void ProductKetExpNode::info() {
    std::cout << "|" << bits << ">";
}
