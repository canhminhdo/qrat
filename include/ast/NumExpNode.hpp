//
// Created by CanhDo on 2024/11/19.
//

#ifndef NUMEXPNODE_HPP
#define NUMEXPNODE_HPP

#include <variant>

#include "ast/ExpNode.hpp"

enum class NumType {
    INT,
    REAL
    // todo: need to support Cpx
};

class NumExpNode : public ExpNode {
public:
    NumExpNode(NumType type, const char *valStr);

    explicit NumExpNode(double value);

    ~NumExpNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isInt();

    int getIntVal() const;

    double getFloatVal() const;

    bool isZeroOrOne() const;

    bool isZero() const;

    bool isOne() const;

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
};

#endif //NUMEXPNODE_HPP
