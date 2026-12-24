//
// Created by CanhDo on 2024/11/20.
//

#ifndef UNITARYSTMNODE_HPP
#define UNITARYSTMNODE_HPP

#include "ast/QVarExpNode.hpp"
#include "ast/StmNode.hpp"
#include "core/SyntaxProg.hpp"
#include "ir/operations/OpType.hpp"
#include "ir/Definitions.hpp"

class UnitaryStmNode : public StmNode {
public:
    UnitaryStmNode(int name, qc::OpType type, std::vector<QVarExpNode *> controls, std::vector<QVarExpNode *> targets,
                   std::vector<qc::fp> parameters = {});

    ~UnitaryStmNode();

    void eval() override {
    };

    // equal gates on equal qubits with equal parameters are one node
    std::size_t getHash() const override;

    bool isEqual(const Node &other) const override;

    bool isShared() const override;

    const std::vector<QVarExpNode *> &getControls() const;

    const std::vector<QVarExpNode *> &getTargets() const;

    // the controls, then the targets, in operand order
    std::vector<QVarExpNode *> getOperands() const;

    std::vector<qc::fp> getParams() const;

    qc::OpType getOpType() const;

    int getName() const;

    void dump(bool recursive) override;

    void info() override;

private:
    void printOperation();

    int name;
    qc::OpType type;
    std::vector<QVarExpNode *> controls;
    std::vector<QVarExpNode *> targets;
    std::vector<qc::fp> parameters;
};

#endif //UNITARYSTMNODE_HPP
