//
// Created by CanhDo on 2026/12/20.
//

#ifndef CONTINUESTMNODE_HPP
#define CONTINUESTMNODE_HPP

#include "ast/StmNode.hpp"

class ContinueStmNode : public StmNode {
public:
    void eval() override {
    };

    ~ContinueStmNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isShared() const override;

    void dump(bool recursive) override;

    const char *getName() const;

    void info() override;

private:
    inline static const char *name = "continue";
};

inline const char *ContinueStmNode::getName() const {
    return name;
}

#endif //CONTINUESTMNODE_HPP
