//
// Created by CanhDo on 2026/12/15.
//

#ifndef MEASASSIGNSTMNODE_HPP
#define MEASASSIGNSTMNODE_HPP

#include "ast/CVarExpNode.hpp"
#include "ast/MeasExpNode.hpp"
#include "ast/StmNode.hpp"

// `x := M[q];`, `a[i] := M[q];` or `M[q];`: measures qubit q and stores the outcome in its target, a classical
// variable, if it has one. The target of `M[q];` is null, so that measurement keeps nothing.
class MeasAssignStmNode : public StmNode {
public:
    MeasAssignStmNode(CVarExpNode *target, MeasExpNode *meas);

    ~MeasAssignStmNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isShared() const override;

    bool hasTarget() const;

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
