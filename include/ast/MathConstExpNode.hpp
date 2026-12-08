//
// Created by CanhDo on 2026/12/04.
//

#ifndef MATHCONSTEXPNODE_HPP
#define MATHCONSTEXPNODE_HPP

#include "ast/ExpNode.hpp"

// Named constants allowed in ket coefficients. All three lie in Q[omega], so
// the exact backend represents them without rounding.
enum class MathConstType {
    IMAG_UNIT,// i = omega^2
    OMEGA,    // omega = e^{i pi/4}
    SQRT2,    // sqrt(2) = omega - omega^3
};

inline static const char *mathConstNames[] = {"i", "omega", "sqrt2"};

class MathConstExpNode : public ExpNode {
public:
    explicit MathConstExpNode(MathConstType type);

    ~MathConstExpNode() override = default;

    MathConstType getType() const;

    // the constant spelled by name, or false if name is not one
    static bool fromName(const char *name, MathConstType &type);

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    MathConstType type;
};

#endif//MATHCONSTEXPNODE_HPP
