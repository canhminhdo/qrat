//
// Created by CanhDo on 2024/11/21.
//

#include "dd/mqt/DDSimulation.hpp"
#include "Configuration.hpp"
#include "ast/InitExpNode.hpp"
#include "ast/KetExpNode.hpp"
#include "ast/UnitaryStmNode.hpp"
#include "core/Token.hpp"
#include "core/VarSymbol.hpp"
#include "dd/Edge.hpp"
#include "dd/GateMatrixDefinitions.hpp"
#include "dd/Operations.hpp"
#include "dd/Package.hpp"
#include "dd/mqt/GateMatrixDefinitionExt.hpp"
#include "dd/StateOutput.hpp"
#include "dd/SubspaceAlgebra.hpp"
#include <cmath>
#include <complex>
#include <sstream>
#include <stdexcept>
#include <string>

// using DDPackage = typename dd::Package<DDSimulationPackageConfig>;
DDSimulation::DDSimulation(SyntaxProg *prog) : SimulationBase{prog},
                                               dd{std::make_unique<DDPackage>(prog->getNqubits())} {
    initialize();
}

DDSimulation::~DDSimulation() {
    dd->garbageCollect(true);
}

QState DDSimulation::getInitialState() const {
    return initialState;
}

qc::VectorDD DDSimulation::generateRandomState() {
    // Uniform distribution for theta in [0, pi]
    std::uniform_real_distribution<dd::fp> dist_theta(0.0, dd::PI_4);
    // Uniform distribution for phi in [0, 2*pi]
    std::uniform_real_distribution<dd::fp> dist_phi(0.0, 2 * dd::PI_4);
    // Generate random theta and phi
    dd::fp theta = dist_theta(mt);
    dd::fp phi = dist_phi(mt);

    // Apply R_y and R_z gates to make a random state
    auto v = dd->makeBasisState(1, std::vector<bool>{false});
    auto gateRY = dd->makeGateDD(dd::ryMat(theta), 0);
    auto gateRZ = dd->makeGateDD(dd::rzMat(phi), 0);
    auto v1 = dd->multiply(gateRY, v);
    auto v2 = dd->multiply(gateRZ, v1);
    return v2;
}

void DDSimulation::ensureProjector(PropExpNode *propNode) {
    if (projectorMap.find(propNode) == projectorMap.end()) {
        projectorMap[propNode] = buildProjector(propNode);
        // projectorMap[propNode].printMatrix<dd::mNode>(nqubits);
    }
}

std::unordered_map<PropExpNode *, qc::MatrixDD, DDSimulation::PropHash, DDSimulation::PropEqual>
DDSimulation::getProjectorMap() {
    return projectorMap;
}

qc::Controls DDSimulation::buildControls(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits) {
    qc::Controls controls;
    for (std::size_t i = 0; i < stm->getControls().size(); i++) {
        controls.insert({qubits.at(i)});
    }
    return controls;
}

qc::Targets DDSimulation::buildTargets(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits) {
    return {qubits.begin() + static_cast<std::ptrdiff_t>(stm->getControls().size()), qubits.end()};
}

qc::MatrixDD DDSimulation::outerProduct(const qc::VectorDD &v, qc::Qubit target) {
    if (v.isTerminal() || !v.p->e[0].isTerminal() || !v.p->e[1].isTerminal()) {
        throw std::runtime_error("Only support the outer product of a one-qubit state");
    }
    const auto a = static_cast<std::complex<dd::fp>>(dd->cn.lookup(v.w * v.p->e[0].w));
    const auto b = static_cast<std::complex<dd::fp>>(dd->cn.lookup(v.w * v.p->e[1].w));
    const dd::GateMatrix mat{std::norm(a), a * std::conj(b), b * std::conj(a), std::norm(b)};
    const auto projector = dd->makeGateDD(mat, target);
    dd->incRef(projector);
    return projector;
}

qc::MatrixDD DDSimulation::outerProduct(const dd::TwoQubitGateMatrix &mat, qc::Qubit target1, qc::Qubit target2) {
    const auto projector = dd->makeTwoQubitGateDD(mat, target1, target2);
    dd->incRef(projector);
    return projector;
}

qc::MatrixDD DDSimulation::buildProjector(PropExpNode *propNode) {
    auto size = propNode->getVars().size();
    if (size == 1) {
        return buildProjectorOne(propNode);
    }
    if (size == 2) {
        return buildProjectorTwo(propNode);
    }
    throw std::runtime_error("Only support property with one or two variables");
}

qc::MatrixDD DDSimulation::buildProjectorOne(PropExpNode *propNode) {
    auto target = getQubit(propNode->getVars().at(0));
    if (auto *ketNode = dynamic_cast<KetExpNode *>(propNode->getExpr())) {
        if (ketNode->getType() == KetType::KET_ZERO) {
            auto v0 = dd->makeBasisState(1, std::vector<bool>{false});
            return outerProduct(v0, target);
        }
        if (ketNode->getType() == KetType::KET_ONE) {
            auto v1 = dd->makeBasisState(1, std::vector<bool>{true});
            return outerProduct(v1, target);
        }
        if (ketNode->getType() == KetType::KET_PLUS) {
            auto v1 = dd->makeBasisState(1, std::vector<dd::BasisStates>{dd::BasisStates::plus});
            return outerProduct(v1, target);
        }
        if (ketNode->getType() == KetType::KET_MINUS) {
            auto v1 = dd->makeBasisState(1, std::vector<dd::BasisStates>{dd::BasisStates::minus});
            return outerProduct(v1, target);
        }
        throw std::runtime_error("Only support initialization with |0>, |1>, |+>, |->, or initial state");
    }
    if (auto *initNode = dynamic_cast<InitExpNode *>(propNode->getExpr())) {
        return outerProduct(initStateMap.at(static_cast<int>(getQubit(initNode->getVar()))), target);
    }
    throw std::runtime_error("Only support projector from |0>, |1>, |+>, |->, or the initial state");
}

qc::MatrixDD DDSimulation::buildProjectorTwo(PropExpNode *propNode) {
    auto target1 = getQubit(propNode->getVars().at(0));
    auto target2 = getQubit(propNode->getVars().at(1));
    // assert(target1 == target2 - 1);
    if (auto *ketNode = dynamic_cast<KetExpNode *>(propNode->getExpr())) {
        if (ketNode->getType() == KetType::KET_PHI_PLUS) {
            return outerProduct(PHI_PLUS_MAT, target1, target2);
        }
        if (ketNode->getType() == KetType::KET_PHI_MINUS) {
            return outerProduct(PHI_MINUS_MAT, target1, target2);
        }
        if (ketNode->getType() == KetType::KET_PSI_PLUS) {
            return outerProduct(PSI_PLUS_MAT, target1, target2);
        }
        if (ketNode->getType() == KetType::KET_PSI_MINUS) {
            return outerProduct(PSI_MINUS_MAT, target1, target2);
        }
    }
    throw std::runtime_error("Only support projector from |phi+>, |phi->, |psi+>, or |psi->");
}

void DDSimulation::initialize() {
    initQState();
}

void DDSimulation::initQState() {
    // random states are drawn in declaration order, the elements of an array in index order
    for (const auto *var: prog->getQVars()) {
        for (int element = 0; element < var->getNumSlots(); element++) {
            const auto position = static_cast<int>(getQubit(var, element));
            if (Node *node = var->getQInitValue(element); node != nullptr) {
                auto *ketNode = dynamic_cast<KetExpNode *>(node);
                if (ketNode != nullptr && ketNode->getType() == KetType::KET_RANDOM) {
                    initStateMap[position] = generateRandomState();
                } else {
                    // a one-qubit ket expression, scaled to unit length
                    const auto amps = subspace::initAmplitudes<std::complex<double>>(dynamic_cast<ExpNode *>(node));
                    initStateMap[position] = dd->makeStateFromVector(dd::CVec{amps[0], amps[1]});
                }
            } else {
                // not initialized, then set to |0> as default
                initStateMap[position] = dd->makeBasisState(1, std::vector<bool>{false});
            }
        }
    }
    assert(nqubits > 0);
    // building initial state
    initialState = initStateMap.at(0);
    for (std::size_t i = 1; i < nqubits; i++) {
        initialState = dd->kronecker(initStateMap.at(static_cast<int>(i)), initialState, i);
    }
    dd->incRef(initialState);
}

qc::VectorDD DDSimulation::applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, qc::VectorDD v) {
    auto controls = buildControls(stm, qubits);
    qc::Targets targets = buildTargets(stm, qubits);
    auto params = stm->getParams();
    qc::StandardOperation op = StandardOperation(controls, targets, stm->getOpType(), params);
    auto gate = dd::getDD<DDSimulationPackageConfig>(&op, *dd);
    auto v1 = dd->multiply(gate, v);
    return v1;
}

QState DDSimulation::applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, const QState &v) {
    return applyGate(stm, qubits, v.mqt());
}

void DDSimulation::incRef(qc::VectorDD &v) {
    dd->incRef(v);
}

void DDSimulation::decRef(qc::VectorDD &v) {
    dd->decRef(v);
}

void DDSimulation::incRef(const QState &v) {
    dd->incRef(v.mqt());
}

void DDSimulation::decRef(const QState &v) {
    dd->decRef(v.mqt());
}

bool DDSimulation::isUnreferenced(const QState &v) const {
    return v.mqt().p->ref == 0;
}

bool DDSimulation::garbageCollect(bool force) {
    return dd->garbageCollect(force);
}

SimulationBase::MeasureResult DDSimulation::measureWithProb(qc::Qubit qubit, const QState &v) {
    const auto target = static_cast<dd::Qubit>(qubit);
    const auto &state = v.mqt();
    const auto [pZero, pOne] = dd->determineMeasurementProbabilities(state, target);
    if (std::abs(pZero + pOne - 1) > 0.001) {
        throw std::runtime_error("Numerical instability occurred during measurement: |alpha|^2 + |beta|^2 = " +
                                 std::to_string(pZero) + " + " + std::to_string(pOne) + " = " +
                                 std::to_string(pZero + pOne) + ", but should be 1!");
    }
    // the state after an outcome, scaled to unit length
    const auto collapse = [&](const dd::GateMatrix &outcome, dd::fp prob) {
        if (prob == 0.0) {
            return qc::VectorDD::zero();
        }
        auto e = dd->multiply(dd->makeGateDD(outcome, target), state);
        e.w = dd->cn.lookup(e.w / std::sqrt(prob));
        return e;
    };
    const auto v0 = collapse(PROJ_ZERO_MAT, pZero);
    const auto v1 = collapse(PROJ_ONE_MAT, pOne);
    return {QState{v0}, Prob{pZero}, QState{v1}, Prob{pOne}};
}

qc::VectorDD DDSimulation::project(qc::MatrixDD projector, qc::VectorDD v) {
    return dd->multiply(projector, v);
}

QOperator DDSimulation::projAtom(PropExpNode *propNode) {
    ensureProjector(propNode);
    return projectorMap[propNode];
}

qc::MatrixDD DDSimulation::liftLocal(const std::vector<std::size_t> &qubits, const std::vector<std::complex<double>> &mat) {
    using C = std::complex<double>;
    struct Ops {
        DDPackage &pkg;
        qc::MatrixDD zero() { return qc::MatrixDD::zero(); }
        bool isZero(const qc::MatrixDD &m) { return m.w.exactlyZero(); }
        qc::MatrixDD scaledIdentity(const C &c) { return qc::MatrixDD::terminal(pkg.cn.lookup(c)); }
        qc::MatrixDD matrixUnit(std::size_t q, int a, int b) {
            dd::GateMatrix unit{};
            unit[2 * a + b] = 1.0;
            return pkg.makeGateDD(unit, static_cast<qc::Qubit>(q));
        }
        qc::MatrixDD multiply(const qc::MatrixDD &x, const qc::MatrixDD &y) { return pkg.multiply(x, y); }
        qc::MatrixDD add(const qc::MatrixDD &x, const qc::MatrixDD &y) { return pkg.add(x, y); }
    } ops{*dd};
    return subspace::liftLocalOperator(qubits, mat, ops);
}

std::vector<std::complex<double>> DDSimulation::readLocal(const qc::MatrixDD &op, const std::vector<std::size_t> &qubits) {
    // op = P (x) I with P on the listed qubits: P[r][c] is the entry of op at
    // the global indices of r and c, every other qubit |0>
    const auto basis = subspace::localBasisBits(nqubits, qubits);
    const auto d = basis.size();
    std::vector<std::complex<double>> mat(d * d);
    // A terminal matrix is a scaled identity. MQT's getValueByPath returns
    // its weight for every path when the root itself is terminal.
    if (op.isTerminal()) {
        for (std::size_t i = 0; i < d; ++i) {
            mat[i * d + i] = static_cast<std::complex<double>>(op.w);
        }
        return mat;
    }
    std::string path(nqubits, '0');
    for (std::size_t r = 0; r < d; r++) {
        for (std::size_t c = 0; c < d; c++) {
            // MQT selects one of four children by (row bit, column bit).
            for (const auto q: qubits) {
                path[q] = static_cast<char>('0' + 2 * basis[r][q] + basis[c][q]);
            }
            mat[r * d + c] = op.getValueByPath(nqubits, path);
        }
    }
    return mat;
}

QOperator DDSimulation::projSpan(SpanExpNode *spanNode) {
    std::vector<std::size_t> qubits;
    for (auto *ref: spanNode->getVars()) {
        qubits.push_back(getQubit(ref));
    }
    return liftLocal(qubits, subspace::spanProjector<std::complex<double>>(spanNode));
}

QOperator DDSimulation::projGeneral(const QOperator &a, const QOperator &b, const std::vector<int> &support, bool meet) {
    const std::vector<std::size_t> qubits(support.begin(), support.end());
    const std::size_t d = std::size_t{1} << qubits.size();
    return liftLocal(qubits, subspace::meetOrJoinLocal(readLocal(a.mqt(), qubits), readLocal(b.mqt(), qubits), d, meet));
}

QOperator DDSimulation::projIdentity() {
    return dd->makeIdent();
}

QOperator DDSimulation::projZero() {
    return qc::MatrixDD::zero();
}

QOperator DDSimulation::projMultiply(const QOperator &a, const QOperator &b) {
    return dd->multiply(a.mqt(), b.mqt());
}

QOperator DDSimulation::projAdd(const QOperator &a, const QOperator &b) {
    return dd->add(a.mqt(), b.mqt());
}

QOperator DDSimulation::projNegate(const QOperator &a) {
    const auto &e = a.mqt();
    const auto w = static_cast<dd::ComplexValue>(e.w);
    return qc::MatrixDD{e.p, dd->cn.lookup(-w.r, -w.i)};
}

QOperator DDSimulation::projAdjoint(const QOperator &a) {
    return dd->conjugateTranspose(a.mqt());
}

bool DDSimulation::projEqual(const QOperator &a, const QOperator &b) {
    return a.mqt() == b.mqt();
}

void DDSimulation::keepProjector(const QOperator &p) {
    dd->incRef(p.mqt());
}

bool DDSimulation::testProjector(const QState &v, const QOperator &p) {
    auto v1 = dd->multiply(p.mqt(), v.mqt());
    if (v1.isZeroTerminal()) {
        return v.isZeroTerminal();
    }
    // P·v == c·v forces c = 1 for a projector, so comparing nodes is enough
    return v.mqt().p == v1.p;
    // todo: should check structure similarity during checking fidelity for fast comparison
    // auto fd = dd->fidelity(v1, v);
    // std::cout << "Fidelity: " << fd << std::endl;
    // return std::abs(fd - 1) < Configuration::fidelityThreshold;
}

qc::fp DDSimulation::fidelity(qc::VectorDD v1, qc::VectorDD v2) {
    return dd->fidelity(v1, v2);
}

void DDSimulation::printState(const QState &v) const {
    const auto precision = std::cout.precision(3);
    stateOutput::printVector(v.mqt(), nqubits,
                             [](const qc::VectorDD &e, std::size_t q) { return !e.isTerminal() && e.p->v == q; },
                             [&](const std::string &path) { std::cout << v.mqt().getValueByPath(nqubits, path); });
    std::cout.precision(precision);
}

std::string DDSimulation::basisProb(const QState &v, const std::string &basis) const {
    const auto c = v.mqt().getValueByPath(nqubits, basis);
    std::ostringstream os;
    os << std::norm(c);
    return os.str();
}

std::string DDSimulation::basisAmplitude(const QState &v, const std::string &basis) const {
    const auto c = v.mqt().getValueByPath(nqubits, basis);
    std::ostringstream os;
    os << c;
    return os.str();
}

void DDSimulation::dump() {
    for (auto &qVar: qVarMap) {
        std::cout << Token::name(qVar.first) << " -> " << qVar.second << std::endl;
    }
    for (auto &refQVar: revQVarMap) {
        std::cout << refQVar.first << " -> " << refQVar.second << std::endl;
    }
    for (auto &qVarVal: initStateMap) {
        std::cout << revQVarMap.at(qVarVal.first) << " -> " << std::endl;
        qVarVal.second.printVector<dd::vNode>();
    }
    std::cout << "Initial state: " << std::endl;
    initialState.printVector<dd::vNode>();
    std::cout << "Projectors " << std::endl;
    for (auto &projector: projectorMap) {
        std::cout << "Property: " << std::endl;
        projector.first->dump(true);
        projector.second.printMatrix<dd::mNode>(nqubits);
    }
}
