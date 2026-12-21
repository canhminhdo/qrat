//
// Created by CanhDo on 2026/12/15.
//

#ifndef CLASSICALEVAL_HPP
#define CLASSICALEVAL_HPP

#include "ast/AssignStmNode.hpp"
#include "ast/ExpNode.hpp"
#include "ast/MeasAssignStmNode.hpp"
#include "core/CState.hpp"
#include "core/CStateTable.hpp"
#include <vector>

// Evaluation of classical expressions and assignments on a classical state.
namespace classical {
    int eval(ExpNode *exp, const CState &c);

    // the classical state after the assignment
    CState assign(AssignStmNode *stm, CState c, CStateTable &table);

    // apply an assignment to temporary values without interning them
    void assignInPlace(AssignStmNode *stm, std::vector<int> &values);

    // the classical state with the outcome (0 or 1) of the measurement stored in its target; nothing for M[q];
    CState storeOutcome(MeasAssignStmNode *stm, CState c, int outcome, CStateTable &table);

    // store the outcome of the measurement in its target within temporary values, without interning them; nothing for M[q];
    void storeOutcomeInPlace(MeasAssignStmNode *stm, std::vector<int> &values, int outcome);

    // whether the classical condition of the if or while statement holds
    bool holds(StmNode *stm, ExpNode *cond, const CState &c);
}// namespace classical

#endif//CLASSICALEVAL_HPP
