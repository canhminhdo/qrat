//
// Created by CanhDo on 2024/11/19.
//

#include "ast/OpExpNode.hpp"
#include <iostream>

#include "utility/HashUtil.hpp"

namespace {
    // binding strength used to print the parentheses the tree needs
    int precedence(OpExpType type) {
        switch (type) {
            case OpExpType::OR:
            case OpExpType::ADD:
            case OpExpType::SUB:
                return 1;
            case OpExpType::AND:
            case OpExpType::MUL:
            case OpExpType::DIV:
                return 2;
            case OpExpType::NOT:
            case OpExpType::MINUS:
                return 3;
            default:
                return 4;
        }
    }

    // prints an operand, in parentheses if it binds more loosely than its
    // parent (or equally, on the right, since the operators are left-associative)
    void printOperand(ExpNode *operand, int parentPrecedence, bool isRight) {
        auto *op = dynamic_cast<OpExpNode *>(operand);
        const bool unary = op != nullptr && op->getLeft() == nullptr;
        const bool paren = op != nullptr && !unary &&
                           (precedence(op->getType()) < parentPrecedence ||
                            (isRight && precedence(op->getType()) == parentPrecedence));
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
    printOperand(left, prec, false);
    std::cout << " " << getOpName() << " ";
    printOperand(right, prec, true);
}
