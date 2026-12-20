//
// Created by CanhDo on 2026/12/20.
//

#ifndef BREAKSTMNODE_HPP
#define BREAKSTMNODE_HPP

#include "ast/StmNode.hpp"

class BreakStmNode : public StmNode {
public:
    void eval() override {
    };

    ~BreakStmNode() override = default;

    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isShared() const override;

    void dump(bool recursive) override;

    const char *getName() const;

    void info() override;

private:
    inline static const char *name = "break";
};

inline const char *BreakStmNode::getName() const {
    return name;
}

#endif //BREAKSTMNODE_HPP
