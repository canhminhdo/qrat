//
// Created by CanhDo on 2026/07/20.
//

#ifndef SIMULATIONBASE_HPP
#define SIMULATIONBASE_HPP

#include "ast/MeasExpNode.hpp"
#include "ast/PropExpNode.hpp"
#include "ast/QVarExpNode.hpp"
#include "ast/SpanExpNode.hpp"
#include "ast/UnitaryStmNode.hpp"
#include "core/SyntaxProg.hpp"
#include "dd/QOperator.hpp"
#include "dd/QState.hpp"
#include "utility/Prob.hpp"
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

// Abstract quantum-simulation backend. The graph search, interpreter, and
// model export only talk to this interface; DDSimulation (MQT Core,
// floating-point) and DwSimulation (exact-dd, exact arithmetic) implement it.
class SimulationBase {
public:
    explicit SimulationBase(SyntaxProg *prog);

    virtual ~SimulationBase() = default;

    [[nodiscard]] virtual bool isExact() const = 0;

    [[nodiscard]] virtual QState getInitialState() const = 0;

    // the gate on the given qubits: its controls, then its targets, in operand order
    [[nodiscard]] virtual QState applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, const QState &v) = 0;

    virtual void incRef(const QState &v) = 0;

    virtual void decRef(const QState &v) = 0;

    [[nodiscard]] virtual bool isUnreferenced(const QState &v) const = 0;

    virtual bool garbageCollect(bool force = false) = 0;

    struct MeasureResult {
        QState zero;
        Prob pZero;
        QState one;
        Prob pOne;
    };

    [[nodiscard]] virtual MeasureResult measureWithProb(qc::Qubit qubit, const QState &v) = 0;

    [[nodiscard]] virtual QState dropGlobalFactor(const QState &v) const {
        return v;
    }

    // Compile a property formula into its projector.
    void initProperty(ExpNode *expNode);

    // Compile every named property of the program.
    void initProperty2();

    // v satisfies the formula iff v lies in the subspace the formula denotes.
    bool test(const QState &v, ExpNode *expNode);

    virtual void printState(const QState &v) const = 0;

    void printQubitOrder() const;

    [[nodiscard]] virtual std::string basisProb(const QState &v, const std::string &basis) const = 0;

    [[nodiscard]] virtual std::string basisAmplitude(const QState &v, const std::string &basis) const = 0;

    virtual void dump() = 0;

    // the position in the quantum state of an element of a qubit variable (element 0 of a scalar)
    [[nodiscard]] qc::Qubit getQubit(const VarSymbol *var, int element = 0) const;

    // the position of a qubit with a constant index
    [[nodiscard]] qc::Qubit getQubit(const QVarExpNode *ref) const;

    struct PropHash {
        std::size_t operator()(const PropExpNode *node) const {
            return node->getHash();
        }
    };

    struct PropEqual {
        bool operator()(const PropExpNode *lhs, const PropExpNode *rhs) const {
            return lhs->isEqual(*rhs);
        }
    };

protected:
    // --- projector algebra implemented by each backend ---

    virtual QOperator projAtom(PropExpNode *propNode) = 0;

    // projector onto span[...]{...}, tensored with the identity on the other qubits
    virtual QOperator projSpan(SpanExpNode *spanNode) = 0;

    // projector onto the meet (and) or join (or) of two projectors that act only on support
    virtual QOperator projGeneral(const QOperator &a, const QOperator &b, const std::vector<int> &support, bool meet) = 0;

    virtual QOperator projIdentity() = 0;

    virtual QOperator projZero() = 0;

    virtual QOperator projMultiply(const QOperator &a, const QOperator &b) = 0;

    virtual QOperator projAdd(const QOperator &a, const QOperator &b) = 0;

    virtual QOperator projNegate(const QOperator &a) = 0;

    virtual QOperator projAdjoint(const QOperator &a) = 0;

    virtual bool projEqual(const QOperator &a, const QOperator &b) = 0;

    virtual void keepProjector(const QOperator &p) = 0;

    virtual bool testProjector(const QState &v, const QOperator &p) = 0;

    void initQVarMap();

    // program
    SyntaxProg *prog;
    std::size_t nqubits{};

    // mapping from a qubit variable to the position of its first element, and from a position to its name
    using QuantumVariableMap = std::map<int, int>;
    using RevQuantumVariableMap = std::map<int, std::string>;
    QuantumVariableMap qVarMap;
    RevQuantumVariableMap revQVarMap;

    // for random state generation
    std::mt19937 mt{};

private:
    // A property formula compiled to the closed subspace it denotes
    struct CompiledProp {
        std::vector<int> support;// sorted qubits the projector acts on non-trivially
        QOperator proj;          // projector onto the subspace, on all qubits
        bool diagonal;           // proj is diagonal in the computational basis
    };

    const CompiledProp &compile(ExpNode *expNode);

    CompiledProp complement(const CompiledProp &a);

    CompiledProp meetOrJoin(const CompiledProp &a, const CompiledProp &b, bool meet);

    // mapping from property formula to its compiled projector
    std::unordered_map<ExpNode *, CompiledProp> propCache;
};
#endif//SIMULATIONBASE_HPP
