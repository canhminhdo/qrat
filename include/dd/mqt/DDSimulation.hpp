//
// Created by CanhDo on 2024/11/21.
//

#ifndef DDSIMULATION_HPP
#define DDSIMULATION_HPP

#include "ast/MeasExpNode.hpp"
#include "ast/PropExpNode.hpp"
#include "ast/UnitaryStmNode.hpp"
#include "core/SyntaxProg.hpp"
#include "dd/DDDefinitions.hpp"
#include "dd/Package_fwd.hpp"
#include "dd/SimulationBase.hpp"
#include "ir/QuantumComputation.hpp"
#include <complex>
#include <unordered_map>
#include <vector>

using qc::Control;
using qc::Controls;
using qc::Qubit;
using qc::StandardOperation;

class DDSimulation : public SimulationBase {
public:
    DDSimulation(SyntaxProg *prog);

    ~DDSimulation() override;

    bool isExact() const override {
        return false;
    }

    QState getInitialState() const override;

    dd::VectorDD generateRandomState();

    void initialize();

    void initQState();

    qc::Controls buildControls(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits);

    qc::Targets buildTargets(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits);

    dd::MatrixDD buildProjector(PropExpNode *propNode);

    dd::MatrixDD buildProjectorOne(PropExpNode *propNode);

    dd::MatrixDD buildProjectorTwo(PropExpNode *propNode);

    dd::VectorDD applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, dd::VectorDD v);

    QState applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, const QState &v) override;

    void incRef(dd::VectorDD &v);

    void decRef(dd::VectorDD &v);

    void incRef(const QState &v) override;

    void decRef(const QState &v) override;

    bool garbageCollect(bool force = false) override;

    MeasureResult measureWithProb(qc::Qubit qubit, const QState &v) override;

    dd::VectorDD project(dd::MatrixDD projector, dd::VectorDD v);

    qc::fp fidelity(dd::VectorDD v1, dd::VectorDD v2);

    void printState(const QState &v) const override;

    std::string basisProb(const QState &v, const std::string &basis) const override;

    std::string basisAmplitude(const QState &v, const std::string &basis) const override;

    void dump() override;

    void checkQubitRange(dd::Qubit qubit) {
        if (qubit > nqubits) {
            throw std::runtime_error("Qubit index out of range");
        }
    }

    std::unordered_map<PropExpNode *, dd::MatrixDD, ::DDSimulation::PropHash, ::DDSimulation::PropEqual>
    getProjectorMap();

    ///---------------------------------------------------------------------------
    ///                            \n Operations \n
    ///---------------------------------------------------------------------------

#define DEFINE_SINGLE_TARGET_OPERATION(op)                                   \
    StandardOperation op(const Qubit target) {                               \
        return mc##op(Controls{}, target);                                   \
    }                                                                        \
    StandardOperation c##op(const Control &control, const Qubit target) {    \
        return mc##op(Controls{control}, target);                            \
    }                                                                        \
    StandardOperation mc##op(const Controls &controls, const Qubit target) { \
        checkQubitRange(target);                                             \
        return StandardOperation(controls, target, qc::opTypeFromString(#op)); \
    }

    DEFINE_SINGLE_TARGET_OPERATION(i)
    DEFINE_SINGLE_TARGET_OPERATION(x)
    DEFINE_SINGLE_TARGET_OPERATION(y)
    DEFINE_SINGLE_TARGET_OPERATION(z)
    DEFINE_SINGLE_TARGET_OPERATION(h)
    DEFINE_SINGLE_TARGET_OPERATION(s)
    DEFINE_SINGLE_TARGET_OPERATION(sdg)
    DEFINE_SINGLE_TARGET_OPERATION(t)
    DEFINE_SINGLE_TARGET_OPERATION(tdg)
    DEFINE_SINGLE_TARGET_OPERATION(v)
    DEFINE_SINGLE_TARGET_OPERATION(vdg)
    DEFINE_SINGLE_TARGET_OPERATION(sx)
    DEFINE_SINGLE_TARGET_OPERATION(sxdg)

#undef DEFINE_SINGLE_TARGET_OPERATION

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
    void ensureProjector(PropExpNode *propNode);

    // |v><v| of a one-qubit state
    dd::MatrixDD outerProduct(const dd::VectorDD &v, qc::Qubit target);

    // a two-qubit projector given by its matrix
    dd::MatrixDD outerProduct(const dd::TwoQubitGateMatrix &mat, qc::Qubit target1, qc::Qubit target2);

    // dense local operator on the listed qubits, tensored with the identity on the others
    dd::MatrixDD liftLocal(const std::vector<std::size_t> &qubits, const std::vector<std::complex<double>> &mat);

    // local matrix of an operator that acts as the identity outside qubits
    std::vector<std::complex<double>> readLocal(const dd::MatrixDD &op, const std::vector<std::size_t> &qubits);

    // mqt dd package
    std::unique_ptr<dd::Package> dd;

    // the initial one-qubit state of each position, placed at that position
    using VectorDDMap = std::map<int, dd::VectorDD>;
    VectorDDMap initStateMap;
    dd::VectorDD initialState{};

    // for properties
    std::unordered_map<PropExpNode *, dd::MatrixDD, PropHash, PropEqual> projectorMap;
};
#endif//DDSIMULATION_HPP
