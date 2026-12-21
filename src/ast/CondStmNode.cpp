//
// Created by CanhDo on 2024/11/20.
//

#include "ast/CondStmNode.hpp"
#include "ast/CondExpNode.hpp"

#include <iostream>

CondStmNode::CondStmNode(ExpNode *cond, StmSeq *then_stm, StmSeq *else_stm)
    : cond{cond}, thenStm{then_stm}, elseStm{else_stm}, measGuard{dynamic_cast<CondExpNode *>(cond) != nullptr} {
}

CondStmNode::~CondStmNode() {
    delete thenStm;
    delete elseStm;
}

ExpNode *CondStmNode::getCond() const {
    return cond;
}

StmSeq *CondStmNode::getThenStm() const {
    return thenStm;
}

StmSeq *CondStmNode::getElseStm() const {
    return elseStm;
}

bool CondStmNode::hasMeasGuard() const {
    return measGuard;
}

void CondStmNode::info() {
    std::cout << "if ";
    cond->info();
    std::cout << " then ";
    if (!thenStm->empty()) {
        thenStm->info();
        std::cout << " ";
    }
    if (!elseStm->empty()) {
        std::cout << "else ";
        elseStm->info();
        std::cout << " ";
    }
    std::cout << "fi;";
}

void CondStmNode::dump(bool recursive) {
    std::cout << "if" << std::endl;
    cond->dump();
    if (recursive) {
        std::cout << "then" << std::endl;
        thenStm->dump();
        if (!elseStm->empty()) {
            std::cout << "else" << std::endl;
            elseStm->dump();
        }
        std::cout << "fi" << std::endl;
    } else {
        std::cout << (elseStm->empty() ? "then ... fi" : "then ... else ... fi") << std::endl;
    }
}
