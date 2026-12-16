//
// Created by CanhDo on 2026/12/15.
//

#ifndef MEASASSIGNSTMNODE_HPP
#define MEASASSIGNSTMNODE_HPP

#include "ast/CVarExpNode.hpp"
#include "ast/MeasExpNode.hpp"
#include "ast/StmNode.hpp"

// `x := M[q];` or `a[i] := M[q];`: measures qubit q and stores the outcome in a classical variable.
class MeasAssignStmNode : public StmNode {
public:
    MeasAssignStmNode(CVarExpNode *target, MeasExpNode *meas);

    ~MeasAssignStmNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isShared() const override;

    CVarExpNode *getTarget() const;

    MeasExpNode *getMeas() const;

    void eval() override {
    }

    void dump(bool recursive) override;

    void info() override;

private:
    CVarExpNode *target;
    MeasExpNode *meas;
};

#endif//MEASASSIGNSTMNODE_HPP
