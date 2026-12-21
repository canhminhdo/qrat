//
// Created by CanhDo on 2024/12/22.
//

#ifndef PROPEXPNODE_HPP
#define PROPEXPNODE_HPP

#include "ExpNode.hpp"
#include "ast/QVarExpNode.hpp"
#include <vector>

class PropExpNode : public ExpNode {
public:
    PropExpNode(QVarExpNode *var, ExpNode *expr);

    PropExpNode(QVarExpNode *var1, QVarExpNode *var2, ExpNode *expr);

    ~PropExpNode() override = default;

    size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    // the qubits, each with a constant index
    const std::vector<QVarExpNode *> &getVars() const;

    ExpNode *getExpr() const;

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    std::vector<QVarExpNode *> vars;
    ExpNode *expr;
};
#endif //PROPEXPNODE_HPP
