//
// Created by CanhDo on 2024/11/19.
//

#include "ast/OpExpNode.hpp"
#include <iostream>

#include "utility/HashUtil.hpp"

namespace {
    // binding strength used to print the parentheses the tree needs:
    // or < and < not < comparisons < + - < * / % < unary minus
    int precedence(OpExpType type) {
        switch (type) {
            case OpExpType::OR:
                return 1;
            case OpExpType::AND:
                return 2;
            case OpExpType::NOT:
                return 3;
            case OpExpType::GT:
            case OpExpType::LT:
            case OpExpType::GE:
            case OpExpType::LE:
            case OpExpType::EQ:
            case OpExpType::NE:
                return 4;
            case OpExpType::ADD:
            case OpExpType::SUB:
                return 5;
            case OpExpType::MUL:
            case OpExpType::DIV:
            case OpExpType::MOD:
                return 6;
            case OpExpType::MINUS:
                return 7;
            default:
                return 8;
        }
    }

    bool isComparison(OpExpType type) {
        return precedence(type) == 4;
    }

    void printOperand(ExpNode *operand, int parentPrecedence, bool tieNeedsParen) {
        auto *op = dynamic_cast<OpExpNode *>(operand);
        const bool unary = op != nullptr && op->getLeft() == nullptr;
        const bool paren = op != nullptr &&
                           (precedence(op->getType()) < parentPrecedence ||
                            (!unary && tieNeedsParen && precedence(op->getType()) == parentPrecedence));
        if (paren) {
            std::cout << "(";
        }
        operand->info();
        if (paren) {
            std::cout << ")";
        }
    }
}// namespace

OpExpNode::OpExpNode(OpExpType type, ExpNode *left, ExpNode *right) : type{type}, left{left}, right{right} {
}

ExpNode *OpExpNode::getLeft() const {
    return left;
}

ExpNode *OpExpNode::getRight() const {
    return right;
}

OpExpType OpExpNode::getType() const {
    return type;
}

const char *OpExpNode::getOpName() {
    return opExpNames[static_cast<int>(type)];
}

std::size_t OpExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed, std::hash<int>{}(static_cast<int>(type)));
    hash = HashUtil::combinedHash(hash, std::hash<ExpNode *>{}(left));
    hash = HashUtil::combinedHash(hash, std::hash<ExpNode *>{}(right));
    return hash;
}

bool OpExpNode::isEqual(const Node &other) const {
    const OpExpNode *otherOp = dynamic_cast<const OpExpNode *>(&other);
    if (otherOp == nullptr || type != otherOp->type || left != otherOp->left || right != otherOp->right)
        return false;
    return true;
}

void OpExpNode::dump(bool recursive) {
    std::cout << "OpType: " << getOpName() << std::endl;
    if (left != nullptr) {
        left->dump();
    }
    if (right != nullptr) {
        right->dump();
    }
}

void OpExpNode::info() {
    const int prec = precedence(type);
    if (left == nullptr) {
        // unary: "not A", "-x"
        std::cout << getOpName() << (type == OpExpType::NOT ? " " : "");
        printOperand(right, prec, true);
        return;
    }
    printOperand(left, prec, isComparison(type));
    std::cout << " " << getOpName() << " ";
    printOperand(right, prec, true);
}
