//
// Created by CanhDo on 2024/11/20.
//

#include "ast/WhileStmNode.hpp"
#include "ast/CondExpNode.hpp"
#include <iostream>

WhileStmNode::WhileStmNode(ExpNode *cond, StmSeq *body)
    : cond{cond}, body{body}, measGuard{dynamic_cast<CondExpNode *>(cond) != nullptr} {
}

WhileStmNode::~WhileStmNode() {
    delete body;
}

ExpNode *WhileStmNode::getCond() const {
    return cond;
}

StmSeq *WhileStmNode::getBody() const {
    return body;
}

bool WhileStmNode::hasMeasGuard() const {
    return measGuard;
}

void WhileStmNode::dump(bool recursive) {
    std::cout << "while " << std::endl;
    cond->dump();
    if (recursive) {
        std::cout << "do " << std::endl;
        body->dump();
        std::cout << "od " << std::endl;
    } else {
        std::cout << "do ... od" << std::endl;
    }
}

void WhileStmNode::info() {
    std::cout << "while ";
    cond->info();
    std::cout << " do ";
    body->info();
    std::cout << " od;";
}
