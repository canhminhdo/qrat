//
// Created by CanhDo on 2024/11/19.
//

#ifndef NUMEXPNODE_HPP
#define NUMEXPNODE_HPP

#include <variant>

#include "ast/ExpNode.hpp"

enum class NumType {
    INT,
    REAL,
    RATIONAL// exact numerator / denominator, also kept as a double
    // todo: need to support Cpx
};

class NumExpNode : public ExpNode {
public:
    NumExpNode(NumType type, const char *valStr);

    explicit NumExpNode(double value);

    // exact rational num/den in lowest terms with den > 0
    NumExpNode(long num, long den);

    ~NumExpNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isInt();

    NumType getType() const;

    int getIntVal() const;

    double getFloatVal() const;

    long getNumerator() const;

    long getDenominator() const;

    bool isZeroOrOne() const;

    bool isZero() const;

    bool isOne() const;

    // negates the value in place; only for a node that is not yet shared
    void negate();

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    union NumVal {
        int intV;
        double floatV;
    };

    NumVal val;
    NumType type;
    // only for NumType::RATIONAL
    long num{0};
    long den{1};
};

#endif //NUMEXPNODE_HPP
