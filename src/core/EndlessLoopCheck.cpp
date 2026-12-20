//
// Created by CanhDo on 2026/12/20.
//

#include "core/EndlessLoopCheck.hpp"
#include "Configuration.hpp"
#include "ast/WhileStmNode.hpp"
#include "core/ClassicalError.hpp"
#include <algorithm>

void EndlessLoopCheck::visit(const ControlFlowGraph &cfg, int pc, const std::vector<int> &values) {
    if (!Configuration::checkAtomicLoops || dynamic_cast<WhileStmNode *>(cfg.at(pc).stm) == nullptr) {
        return;
    }
    if (const int head = findCycle(pc, values); head >= 0) {
        ClassicalError error("Endless loop (it repeats a classical state)");
        error.setStm(cfg.at(head).stm);
        throw error;
    }
}

int EndlessLoopCheck::findCycle(int head, const std::vector<int> &values) {
    minHead = std::min(minHead, head);
    if (head == savedHead && values == savedValues) {
        // the visits since the saved one form one cycle
        return minHead;
    }
    if (++count == power) {
        savedHead = head;
        savedValues = values;
        minHead = head;
        power *= 2;
        count = 0;
    }
    return -1;
}
