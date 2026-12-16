//
// Created by CanhDo on 2026/12/15.
//

#ifndef CVAREXPNODE_HPP
#define CVAREXPNODE_HPP

#include "ast/ExpNode.hpp"
#include "core/VarSymbol.hpp"

// A classical variable that an expression reads or an assignment writes:
// a scalar `x`, or an array　element `a[e]` whose index is a classical expression.
class CVarExpNode : public ExpNode {
public:
    explicit CVarExpNode(VarSymbol *var, ExpNode *index = nullptr);

    ~CVarExpNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    VarSymbol *getVar() const;

    // null for a scalar
    ExpNode *getIndex() const;

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    VarSymbol *var;
    ExpNode *index;
};

#endif//CVAREXPNODE_HPP
