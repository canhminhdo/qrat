//
// Created by CanhDo on 2025/06/04.
//

#include "ast/AtomicStmNode.hpp"
#include "ast/CondStmNode.hpp"
#include "ast/MeasAssignStmNode.hpp"
#include "ast/WhileStmNode.hpp"
#include <iostream>

namespace {
    bool validInAtomic(const StmSeq *seq) {
        for (auto *stm: seq->getStms()) {
            if (auto *condStm = dynamic_cast<CondStmNode *>(stm); condStm != nullptr) {
                if (condStm->hasMeasGuard() || !validInAtomic(condStm->getThenStm()) ||
                    !validInAtomic(condStm->getElseStm())) {
                    return false;
                }
            } else if (auto *whileStm = dynamic_cast<WhileStmNode *>(stm); whileStm != nullptr) {
                if (whileStm->hasMeasGuard() || !validInAtomic(whileStm->getBody())) {
                    return false;
                }
            } else if (dynamic_cast<MeasAssignStmNode *>(stm) != nullptr || dynamic_cast<AtomicStmNode *>(stm) != nullptr) {
                return false;
            }
        }
        return true;
    }
}// namespace

AtomicStmNode::AtomicStmNode(StmSeq *body) : body{body} {
}

AtomicStmNode::~AtomicStmNode() {
    delete body;
}

StmSeq *AtomicStmNode::getBody() const {
    return body;
}

bool AtomicStmNode::isValid() const {
    return !body->empty() && validInAtomic(body);
}

void AtomicStmNode::dump(bool recursive) {
    std::cout << "atomic - " << body->size() << std::endl;
    if (recursive) {
        std::cout << "{" << std::endl;
        body->dump();
        std::cout << "}" << std::endl;
    } else {
        std::cout << "{ ... }" << std::endl;
    }
}

void AtomicStmNode::info() {
    std::cout << "atomic ";
    std::cout << " { ";
    body->info();
    std::cout << " } ";
}
