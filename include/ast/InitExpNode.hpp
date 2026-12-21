//
// Created by CanhDo on 2024/12/22.
//

#ifndef INITEXPNODE_HPP
#define INITEXPNODE_HPP

#include "ExpNode.hpp"
#include "ast/QVarExpNode.hpp"
#include <string>

class InitExpNode : public ExpNode {
public:
    explicit InitExpNode(QVarExpNode *var);

    ~InitExpNode() override = default;

    bool isEqual(const Node &other) const override;

    size_t getHash() const override;

    // the qubit with a constant index
    QVarExpNode *getVar() const;

    void eval() override {
    }

    const char *getName() const;

    void dump(bool recursive = true) override;

    void info() override;

private:
    QVarExpNode *var;
    inline static const char *name = "init";
};

inline const char *InitExpNode::getName() const {
    return name;
}
#endif //INITEXPNODE_HPP
