//
// Created by CanhDo on 2024/11/20.
//

#ifndef CONDSTMNODE_HPP
#define CONDSTMNODE_HPP

#include "ExpNode.hpp"
#include "StmNode.hpp"
#include "StmSeq.hpp"

class CondStmNode : public StmNode {
public:
    CondStmNode() = default;

    CondStmNode(ExpNode *cond, StmSeq *then_stm, StmSeq *else_stm);

    ~CondStmNode();

    ExpNode *getCond() const;

    StmSeq *getThenStm() const;

    StmSeq *getElseStm() const;

    bool hasMeasGuard() const;

    void eval() override {
    };

    void dump(bool recursive) override;

    void info() override;

private:
    ExpNode *cond;
    StmSeq *thenStm;
    StmSeq *elseStm;
    bool measGuard{false};
};

#endif //CONDSTMNODE_HPP
