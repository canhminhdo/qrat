//
// Created by CanhDo on 2024/11/20.
//

#ifndef MEASEXPNODE_HPP
#define MEASEXPNODE_HPP

#include "ExpNode.hpp"
#include "ast/QVarExpNode.hpp"

class MeasExpNode : public ExpNode {
public:
    explicit MeasExpNode(QVarExpNode *qubit);

    ~MeasExpNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    QVarExpNode *getQubit() const;

    void eval() override {
    };

    void dump(bool recursive) override;

    void info() override;

private:
    QVarExpNode *qubit;
};
#endif //MEASEXPNODE_HPP
