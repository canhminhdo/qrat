//
// Created by CanhDo on 2026/12/15.
//

#ifndef ASSIGNSTMNODE_HPP
#define ASSIGNSTMNODE_HPP

#include "ast/CVarExpNode.hpp"
#include "ast/StmNode.hpp"

// `x := e;` or `a[i] := e;`: stores the value of a classical expression in a classical variable.
class AssignStmNode : public StmNode {
public:
    AssignStmNode(CVarExpNode *target, ExpNode *value);

    ~AssignStmNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isShared() const override;

    CVarExpNode *getTarget() const;

    ExpNode *getValue() const;

    void eval() override {
    }

    void dump(bool recursive) override;

    void info() override;

private:
    CVarExpNode *target;
    ExpNode *value;
};

#endif//ASSIGNSTMNODE_HPP
