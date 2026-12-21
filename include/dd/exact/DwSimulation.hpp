//
// Created by CanhDo on 2026/07/20.
//

#ifndef DWSIMULATION_HPP
#define DWSIMULATION_HPP

#include "ast/PropExpNode.hpp"
#include "core/SyntaxProg.hpp"
#include "dd/SimulationBase.hpp"
#include "dd/exact/DwPackage.hpp"
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

// Exact simulation backend on top of exact-dd's DwPackage: amplitudes are
// exact elements of Q[w] (w = e^{i*pi/4}), so only Clifford+T gates are
// supported (validated up front). Post-measurement states are deliberately
// left unnormalized (1/sqrt(p) is not exact in D[w]); every measurement
// probability is computed as the exact ratio <Pv|Pv>/<v|v>.
class DwSimulation : public SimulationBase {
public:
    explicit DwSimulation(SyntaxProg *prog);

    ~DwSimulation() override = default;

    bool isExact() const override {
        return true;
    }

    QState getInitialState() const override;

    QState applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, const QState &v) override;

    void incRef(const QState &v) override;

    void decRef(const QState &v) override;

    bool isUnreferenced(const QState &v) const override;

    bool garbageCollect(bool force = false) override;

    MeasureResult measureWithProb(qc::Qubit qubit, const QState &v) override;

    // sets the root weight to one
    QState dropGlobalFactor(const QState &v) const override;

    void printState(const QState &v) const override;

    std::string basisProb(const QState &v, const std::string &basis) const override;

    std::string basisAmplitude(const QState &v, const std::string &basis) const override;

    void dump() override;

protected:
    QOperator projAtom(PropExpNode *propNode) override;

    QOperator projSpan(SpanExpNode *spanNode) override;

    QOperator projGeneral(const QOperator &a, const QOperator &b, const std::vector<int> &support, bool meet) override;

    QOperator projIdentity() override;

    QOperator projZero() override;

    QOperator projMultiply(const QOperator &a, const QOperator &b) override;

    QOperator projAdd(const QOperator &a, const QOperator &b) override;

    QOperator projNegate(const QOperator &a) override;

    QOperator projAdjoint(const QOperator &a) override;

    bool projEqual(const QOperator &a, const QOperator &b) override;

    void keepProjector(const QOperator &p) override;

    bool testProjector(const QState &v, const QOperator &p) override;

private:
    using vEdge = dd::exact::DwVEdge;
    using mEdge = dd::exact::DwMEdge;
    using Dw = dd::exact::Dw;

    void ensureProjector(PropExpNode *propNode);

    // dense local operator on the listed qubits, tensored with the identity on the others
    mEdge liftLocal(const std::vector<std::size_t> &qubits, const std::vector<Dw> &mat);

    // local matrix of an operator that acts as the identity outside qubits
    std::vector<Dw> readLocal(const mEdge &op, const std::vector<std::size_t> &qubits);

    void validateProgram();

    void validateStmSeq(StmSeq *seq);

    // Throws with a clear message if the gate has no exact representation.
    void checkSupported(UnitaryStmNode *stm);

    const mEdge &buildGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits);

    mEdge buildProjector(PropExpNode *propNode);

    mEdge buildProjectorOne(PropExpNode *propNode);

    mEdge buildProjectorTwo(PropExpNode *propNode);

    void initQState();

    // basis[0] refers to the highest qubit (as in MQT's getValueByPath);
    // exact-dd's vectorEntry() takes bits[i] = qubit i.
    std::vector<bool> basisToBits(const std::string &basis) const;

    // exact dd package
    std::unique_ptr<dd::exact::DwPackage> dd;

    // the initial one-qubit state of each position, placed at that position
    std::map<int, vEdge> initStateMap;
    vEdge initialState{};

    // for properties (cached projectors are incRef'd so GC keeps them)
    std::unordered_map<PropExpNode *, mEdge, PropHash, PropEqual> projectorMap;

    // gate DDs cached per statement and qubits (incRef'd so GC keeps them)
    std::map<std::pair<UnitaryStmNode *, std::vector<qc::Qubit>>, mEdge> gateCache;
};
#endif//DWSIMULATION_HPP
