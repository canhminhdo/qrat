//
// Created by CanhDo on 2026/12/04.
//

#ifndef SPANEXPNODE_HPP
#define SPANEXPNODE_HPP

#include "ast/ExpNode.hpp"
#include "ast/QVarExpNode.hpp"
#include <vector>

// span[q1, ..., qk]{ket1, ..., ketm}: the closed subspace spanned by the
// given kets on the listed qubits (tensored with the identity on the rest).
// The kets need not be normalized or linearly independent.
class SpanExpNode : public ExpNode {
public:
    SpanExpNode(std::vector<QVarExpNode *> vars, std::vector<ExpNode *> kets);

    ~SpanExpNode() override = default;

    // the listed qubits, each with a constant index
    const std::vector<QVarExpNode *> &getVars() const;

    const std::vector<ExpNode *> &getKets() const;

    // every ket is a (scaled) computational basis vector, so the projector is diagonal
    bool isDiagonal() const;

    // number of qubits a ket expression acts on, or -1 if its parts disagree
    static int ketWidth(ExpNode *ket);

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    std::vector<QVarExpNode *> vars;
    std::vector<ExpNode *> kets;
};

#endif//SPANEXPNODE_HPP
