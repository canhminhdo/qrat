//
// Created by CanhDo on 2026/12/04.
//

#ifndef PRODUCTKETEXPNODE_HPP
#define PRODUCTKETEXPNODE_HPP

#include "ast/ExpNode.hpp"
#include <string>

// A product of single-qubit basis kets written as one ket, e.g. |01+->.
class ProductKetExpNode : public ExpNode {
public:
    explicit ProductKetExpNode(std::string bits);

    ~ProductKetExpNode() override = default;

    const std::string &getBits() const;

    // a computational basis vector
    bool isComputational() const;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    void eval() override {
    }

    void dump(bool recursive = true) override;

    void info() override;

private:
    std::string bits;
};

#endif//PRODUCTKETEXPNODE_HPP
