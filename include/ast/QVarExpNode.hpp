//
// Created by CanhDo on 2026/12/20.
//

#ifndef QVAREXPNODE_HPP
#define QVAREXPNODE_HPP

#include "ast/ExpNode.hpp"
#include "core/VarSymbol.hpp"

// a scalar qubit `q` or an element `q[e]` of a qubit array.
class QVarExpNode : public ExpNode {
public:
    explicit QVarExpNode(VarSymbol *var, ExpNode *index = nullptr);

    ~QVarExpNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    VarSymbol *getVar() const;

    // null for a scalar qubit
    ExpNode *getIndex() const;

    // whether the element is known without the classical state
    bool isConstant() const;

    // the element of a constant reference
    int constIndex() const;

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    VarSymbol *var;
    ExpNode *index;
};

#endif//QVAREXPNODE_HPP
