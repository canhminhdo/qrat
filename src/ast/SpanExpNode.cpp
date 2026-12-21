//
// Created by CanhDo on 2026/12/04.
//

#include "ast/SpanExpNode.hpp"
#include "ast/KetExpNode.hpp"
#include "ast/OpExpNode.hpp"
#include "ast/ProductKetExpNode.hpp"
#include "ast/QubitExpNode.hpp"
#include "core/Token.hpp"
#include "utility/HashUtil.hpp"
#include <functional>
#include <iostream>
#include <utility>

SpanExpNode::SpanExpNode(std::vector<QVarExpNode *> vars, std::vector<ExpNode *> kets)
    : vars{std::move(vars)}, kets{std::move(kets)} {
}

const std::vector<QVarExpNode *> &SpanExpNode::getVars() const {
    return vars;
}

const std::vector<ExpNode *> &SpanExpNode::getKets() const {
    return kets;
}

bool SpanExpNode::isDiagonal() const {
    for (auto *ket: kets) {
        if (auto *scaled = dynamic_cast<QubitExpNode *>(ket)) {
            ket = scaled->getKet();
        }
        auto *product = dynamic_cast<ProductKetExpNode *>(ket);
        if (product == nullptr || !product->isComputational()) {
            return false;
        }
    }
    return true;
}

int SpanExpNode::ketWidth(ExpNode *ket) {
    if (auto *product = dynamic_cast<ProductKetExpNode *>(ket)) {
        return static_cast<int>(product->getBits().size());
    }
    if (auto *named = dynamic_cast<KetExpNode *>(ket)) {
        switch (named->getType()) {
            case KetType::KET_PHI_PLUS:
            case KetType::KET_PHI_MINUS:
            case KetType::KET_PSI_PLUS:
            case KetType::KET_PSI_MINUS:
                return 2;
            default:
                return -1;
        }
    }
    if (auto *scaled = dynamic_cast<QubitExpNode *>(ket)) {
        return ketWidth(scaled->getKet());
    }
    if (auto *op = dynamic_cast<OpExpNode *>(ket)) {
        const int right = ketWidth(op->getRight());
        if (op->getType() == OpExpType::MINUS) {
            return right;
        }
        if (op->getType() == OpExpType::ADD || op->getType() == OpExpType::SUB) {
            return ketWidth(op->getLeft()) == right ? right : -1;
        }
    }
    return -1;
}

std::size_t SpanExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed + 11, vars.size());
    for (auto *var: vars) {
        hash = HashUtil::combinedHash(hash, std::hash<QVarExpNode *>{}(var));
    }
    for (auto *ket: kets) {
        hash = HashUtil::combinedHash(hash, std::hash<ExpNode *>{}(ket));
    }
    return hash;
}

bool SpanExpNode::isEqual(const Node &other) const {
    const auto *otherSpan = dynamic_cast<const SpanExpNode *>(&other);
    return otherSpan != nullptr && vars == otherSpan->vars && kets == otherSpan->kets;
}

void SpanExpNode::dump(bool recursive) {
    info();
    std::cout << std::endl;
}

void SpanExpNode::info() {
    std::cout << "span[";
    for (std::size_t i = 0; i < vars.size(); i++) {
        std::cout << (i == 0 ? "" : ", ");
        vars[i]->info();
    }
    std::cout << "]{";
    for (std::size_t i = 0; i < kets.size(); i++) {
        std::cout << (i == 0 ? "" : ", ");
        kets[i]->info();
    }
    std::cout << "}";
}
