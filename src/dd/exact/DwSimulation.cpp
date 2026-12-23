//
// Created by CanhDo on 2026/07/20.
//

#include "dd/exact/DwSimulation.hpp"
#include "Configuration.hpp"
#include "ast/AtomicStmNode.hpp"
#include "ast/CondStmNode.hpp"
#include "ast/InitExpNode.hpp"
#include "ast/KetExpNode.hpp"
#include "ast/WhileStmNode.hpp"
#include "core/Token.hpp"
#include "core/VarSymbol.hpp"
#include "dd/exact/DwGateMatrixDefinitions.hpp"
#include "dd/StateOutput.hpp"
#include "dd/SubspaceAlgebra.hpp"
#include <set>
#include <sstream>

namespace {
const std::set<std::string> SINGLE_TARGET_GATES{
    "i", "x", "y", "z", "h", "s", "sdg", "t", "tdg", "v", "vdg", "sx", "sxdg"};
const std::set<std::string> TWO_TARGET_GATES{"swap", "iswap", "iswapdg", "dcx"};

// exact 1/2 = 1 / sqrt(2)^2
const dd::exact::Dw HALF{1, 0, 0, 0, 2};
}// namespace

DwSimulation::DwSimulation(SyntaxProg *prog)
    : SimulationBase{prog}, dd{std::make_unique<dd::exact::DwPackage>(prog->getNqubits())} {
    validateProgram();
    initQState();
}

void DwSimulation::validateProgram() {
    validateStmSeq(prog->getStmSeq());
}

void DwSimulation::validateStmSeq(StmSeq *seq) {
    if (seq == nullptr) {
        return;
    }
    for (auto *stm: seq->getStms()) {
        if (auto *unitaryStm = dynamic_cast<UnitaryStmNode *>(stm)) {
            checkSupported(unitaryStm);
        } else if (auto *condStm = dynamic_cast<CondStmNode *>(stm)) {
            validateStmSeq(condStm->getThenStm());
            validateStmSeq(condStm->getElseStm());
        } else if (auto *whileStm = dynamic_cast<WhileStmNode *>(stm)) {
            validateStmSeq(whileStm->getBody());
        } else if (auto *atomicStm = dynamic_cast<AtomicStmNode *>(stm)) {
            validateStmSeq(atomicStm->getBody());
        }
    }
}

void DwSimulation::checkSupported(UnitaryStmNode *stm) {
    auto name = qc::toString(stm->getOpType());
    auto nTargets = stm->getTargets().size();
    bool supported = stm->getParams().empty() &&
                     ((nTargets == 1 && SINGLE_TARGET_GATES.count(name) != 0) ||
                      (nTargets == 2 && TWO_TARGET_GATES.count(name) != 0));
    if (!supported) {
        throw std::runtime_error(
            "Error: gate '" + std::string(Token::name(stm->getName())) +
            "' is not supported by the exact backend (Clifford+T only: "
            "i, x, y, z, h, s, sdg, t, tdg, v, vdg, sx, sxdg, "
            "swap, iswap, iswapdg, dcx, and their controlled variants). "
            "Switch back with 'set backend mqt .'");
    }
}

void DwSimulation::initQState() {
    // random states are drawn in declaration order, the elements of an array in index order
    for (const auto *var: prog->getQVars()) {
        for (int element = 0; element < var->getNumSlots(); element++) {
            const auto qubit = static_cast<std::size_t>(getQubit(var, element));
            const auto position = static_cast<int>(qubit);
            if (Node *node = var->getQInitValue(element); node != nullptr) {
                auto *ketNode = dynamic_cast<KetExpNode *>(node);
                if (ketNode != nullptr && ketNode->getType() == KetType::KET_RANDOM) {
                    initStateMap[position] = dd->makeRandomSingleQubitState(mt, 10, qubit);
                } else {
                    // a|0> + b|1> at this qubit, exactly as written (not normalized)
                    const auto amps = subspace::initAmplitudes<Dw>(dynamic_cast<ExpNode *>(node));
                    vEdge state = vEdge::zero();
                    for (std::size_t bit = 0; bit < 2; bit++) {
                        if (amps[bit].isZero()) {
                            continue;
                        }
                        const vEdge basis = dd->makeBasisState(1, std::vector<bool>{bit == 1}, qubit);
                        state = dd->add(state, vEdge{basis.p, amps[bit] * basis.w});
                    }
                    initStateMap[position] = state;
                }
            } else {
                // not initialized, then set to |0> as default
                initStateMap[position] = dd->makeBasisState(1, std::vector<bool>{false}, qubit);
            }
        }
    }
    assert(nqubits > 0);
    // building initial state in ascending qubit order; every per-qubit
    // state is already positioned at its final qubit index, so the factors
    // are combined without re-indexing (incIdx = false)
    initialState = initStateMap.at(0);
    for (std::size_t i = 1; i < nqubits; i++) {
        initialState = dd->kronecker(initStateMap.at(static_cast<int>(i)), initialState, i, false);
    }
    dd->incRef(initialState);
}

QState DwSimulation::getInitialState() const {
    return initialState;
}

const DwSimulation::mEdge &DwSimulation::buildGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits) {
    auto key = std::make_pair(stm, qubits);
    auto it = gateCache.find(key);
    if (it != gateCache.end()) {
        return it->second;
    }
    auto name = qc::toString(stm->getOpType());
    const std::size_t nControls = stm->getControls().size();
    std::vector<std::size_t> controls(qubits.begin(), qubits.begin() + static_cast<std::ptrdiff_t>(nControls));
    mEdge gate;
    if (stm->getTargets().size() == 1) {
        auto target = static_cast<std::size_t>(qubits.at(nControls));
        auto matrix = dd::exact::gates::byName(name);
        gate = dd->makeControlledSingleQubitGateDD(controls, target, matrix);
    } else {
        auto target0 = static_cast<std::size_t>(qubits.at(nControls));
        auto target1 = static_cast<std::size_t>(qubits.at(nControls + 1));
        auto matrix = dd::exact::gates::twoQubitByName(name);
        gate = dd->makeControlledTwoQubitGateDD(controls, target0, target1, matrix);
    }
    // keep cached gates alive across garbage collections
    dd->incRef(gate);
    return gateCache.emplace(std::move(key), gate).first->second;
}

QState DwSimulation::applyGate(UnitaryStmNode *stm, const std::vector<qc::Qubit> &qubits, const QState &v) {
    const auto &gate = buildGate(stm, qubits);
    return QState{dd->multiply(gate, v.exact())};
}

void DwSimulation::incRef(const QState &v) {
    dd->incRef(v.exact());
}

void DwSimulation::decRef(const QState &v) {
    dd->decRef(v.exact());
}

bool DwSimulation::isUnreferenced(const QState &v) const {
    const auto &e = v.exact();
    return e.p != nullptr && e.p->ref == 0;
}

bool DwSimulation::garbageCollect(bool force) {
    return dd->garbageCollect(force);
}

SimulationBase::MeasureResult DwSimulation::measureWithProb(qc::Qubit qubit, const QState &v) {
    auto target = static_cast<std::size_t>(qubit);
    auto r0 = dd->measureOneQubit(v.exact(), target, false);
    auto r1 = dd->measureOneQubit(v.exact(), target, true);
    // <v|v> = <P0 v|P0 v> + <P1 v|P1 v>; stored states are unnormalized, so
    // dividing by the input state's squared norm at EVERY measurement is
    // what makes each probability the correct conditional probability
    auto norm = r0.probability + r1.probability;
    if (norm.isZero()) {
        throw std::runtime_error("Cannot measure the zero state");
    }
    auto invNorm = norm.inverse();
    return {QState{r0.state}, Prob{r0.probability * invNorm},
            QState{r1.state}, Prob{r1.probability * invNorm}};
}

QState DwSimulation::dropGlobalFactor(const QState &v) const {
    const auto &e = v.exact();
    if (e.p == nullptr) {
        return v;
    }
    return QState{dd::exact::DwVEdge{e.p, dd::exact::Dw::one()}};
}

void DwSimulation::ensureProjector(PropExpNode *propNode) {
    if (projectorMap.find(propNode) == projectorMap.end()) {
        auto projector = buildProjector(propNode);
        // keep cached projectors alive across garbage collections
        dd->incRef(projector);
        projectorMap[propNode] = projector;
    }
}

DwSimulation::mEdge DwSimulation::buildProjector(PropExpNode *propNode) {
    auto size = propNode->getVars().size();
    if (size == 1) {
        return buildProjectorOne(propNode);
    }
    if (size == 2) {
        return buildProjectorTwo(propNode);
    }
    throw std::runtime_error("Only support property with one or two variables");
}

DwSimulation::mEdge DwSimulation::buildProjectorOne(PropExpNode *propNode) {
    auto target = static_cast<std::size_t>(getQubit(propNode->getVars().at(0)));
    if (auto *ketNode = dynamic_cast<KetExpNode *>(propNode->getExpr())) {
        if (ketNode->getType() == KetType::KET_ZERO) {
            return dd->makeSingleQubitGateDD(target, {Dw::one(), Dw::zero(), Dw::zero(), Dw::zero()});
        }
        if (ketNode->getType() == KetType::KET_ONE) {
            return dd->makeSingleQubitGateDD(target, {Dw::zero(), Dw::zero(), Dw::zero(), Dw::one()});
        }
        if (ketNode->getType() == KetType::KET_PLUS) {
            return dd->makeSingleQubitGateDD(target, {HALF, HALF, HALF, HALF});
        }
        if (ketNode->getType() == KetType::KET_MINUS) {
            return dd->makeSingleQubitGateDD(target, {HALF, -HALF, -HALF, HALF});
        }
        throw std::runtime_error("Only support initialization with |0>, |1>, |+>, |->, or initial state");
    }
    if (auto *initNode = dynamic_cast<InitExpNode *>(propNode->getExpr())) {
        // |v><v| / <v|v> of the initial single-qubit state of the referenced
        // variable, which is kept as written and so may be unnormalized
        auto initQubit = static_cast<std::size_t>(getQubit(initNode->getVar()));
        const auto &init = initStateMap.at(static_cast<int>(initQubit));
        std::vector<bool> bits0(nqubits, false);
        std::vector<bool> bits1(nqubits, false);
        bits1[initQubit] = true;
        auto a = dd->vectorEntry(init, bits0);
        auto b = dd->vectorEntry(init, bits1);
        const auto inv = (a * a.conjugate() + b * b.conjugate()).inverse();
        return dd->makeSingleQubitGateDD(target, {a * a.conjugate() * inv, a * b.conjugate() * inv,
                                                   b * a.conjugate() * inv, b * b.conjugate() * inv});
    }
    throw std::runtime_error("Only support projector from |0>, |1>, |+>, |->, or the initial state");
}

DwSimulation::mEdge DwSimulation::buildProjectorTwo(PropExpNode *propNode) {
    auto target1 = static_cast<std::size_t>(getQubit(propNode->getVars().at(0)));
    auto target2 = static_cast<std::size_t>(getQubit(propNode->getVars().at(1)));
    const auto O = Dw::zero();
    if (auto *ketNode = dynamic_cast<KetExpNode *>(propNode->getExpr())) {
        if (ketNode->getType() == KetType::KET_PHI_PLUS) {
            return dd->makeTwoQubitGateDD(target1, target2,
                                           {HALF, O, O, HALF,
                                            O, O, O, O,
                                            O, O, O, O,
                                            HALF, O, O, HALF});
        }
        if (ketNode->getType() == KetType::KET_PHI_MINUS) {
            return dd->makeTwoQubitGateDD(target1, target2,
                                           {HALF, O, O, -HALF,
                                            O, O, O, O,
                                            O, O, O, O,
                                            -HALF, O, O, HALF});
        }
        if (ketNode->getType() == KetType::KET_PSI_PLUS) {
            return dd->makeTwoQubitGateDD(target1, target2,
                                           {O, O, O, O,
                                            O, HALF, HALF, O,
                                            O, HALF, HALF, O,
                                            O, O, O, O});
        }
        if (ketNode->getType() == KetType::KET_PSI_MINUS) {
            return dd->makeTwoQubitGateDD(target1, target2,
                                           {O, O, O, O,
                                            O, HALF, -HALF, O,
                                            O, -HALF, HALF, O,
                                            O, O, O, O});
        }
    }
    throw std::runtime_error("Only support projector from |phi+>, |phi->, |psi+>, or |psi->");
}

QOperator DwSimulation::projAtom(PropExpNode *propNode) {
    ensureProjector(propNode);
    return projectorMap[propNode];
}

DwSimulation::mEdge DwSimulation::liftLocal(const std::vector<std::size_t> &qubits, const std::vector<Dw> &mat) {
    struct Ops {
        dd::exact::DwPackage &pkg;
        mEdge zero() { return mEdge::zero(); }
        bool isZero(const mEdge &m) { return m.w.isZero(); }
        mEdge scaledIdentity(const Dw &c) {
            auto id = pkg.makeIdentity();
            return mEdge{id.p, id.w * c};
        }
        mEdge matrixUnit(std::size_t q, int a, int b) {
            std::array<Dw, 4> unit{Dw::zero(), Dw::zero(), Dw::zero(), Dw::zero()};
            unit[2 * a + b] = Dw::one();
            return pkg.makeSingleQubitGateDD(q, unit);
        }
        mEdge multiply(const mEdge &x, const mEdge &y) { return pkg.multiply(x, y); }
        mEdge add(const mEdge &x, const mEdge &y) { return pkg.add(x, y); }
    } ops{*dd};
    return subspace::liftLocalOperator(qubits, mat, ops);
}

std::vector<DwSimulation::Dw> DwSimulation::readLocal(const mEdge &op, const std::vector<std::size_t> &qubits) {
    // op = P (x) I with P on the listed qubits: P[r][c] is the entry of op at
    // the global indices of r and c, every other qubit |0>
    const auto basis = subspace::localBasisBits(nqubits, qubits);
    const auto d = basis.size();
    std::vector<Dw> mat(d * d);
    for (std::size_t r = 0; r < d; r++) {
        for (std::size_t c = 0; c < d; c++) {
            mat[r * d + c] = dd->matrixEntry(op, basis[r], basis[c]);
        }
    }
    return mat;
}

QOperator DwSimulation::projSpan(SpanExpNode *spanNode) {
    std::vector<std::size_t> qubits;
    for (auto *ref: spanNode->getVars()) {
        qubits.push_back(getQubit(ref));
    }
    return liftLocal(qubits, subspace::spanProjector<Dw>(spanNode));
}

QOperator DwSimulation::projGeneral(const QOperator &a, const QOperator &b, const std::vector<int> &support, bool meet) {
    const std::vector<std::size_t> qubits(support.begin(), support.end());
    const std::size_t d = std::size_t{1} << qubits.size();
    return liftLocal(qubits, subspace::meetOrJoinLocal(readLocal(a.exact(), qubits), readLocal(b.exact(), qubits), d, meet));
}

QOperator DwSimulation::projIdentity() {
    return dd->makeIdentity();
}

QOperator DwSimulation::projZero() {
    return mEdge::zero();
}

QOperator DwSimulation::projMultiply(const QOperator &a, const QOperator &b) {
    return dd->multiply(a.exact(), b.exact());
}

QOperator DwSimulation::projAdd(const QOperator &a, const QOperator &b) {
    return dd->add(a.exact(), b.exact());
}

QOperator DwSimulation::projNegate(const QOperator &a) {
    const auto &e = a.exact();
    return mEdge{e.p, -e.w};
}

QOperator DwSimulation::projAdjoint(const QOperator &a) {
    return dd->conjugateTranspose(a.exact());
}

bool DwSimulation::projEqual(const QOperator &a, const QOperator &b) {
    return a.exact() == b.exact();
}

void DwSimulation::keepProjector(const QOperator &p) {
    dd->incRef(p.exact());
}

bool DwSimulation::testProjector(const QState &v, const QOperator &p) {
    auto v1 = dd->multiply(p.exact(), v.exact());
    if (v1.isZeroTerminal()) {
        return v.isZeroTerminal();
    }
    // P·v == c·v forces c = 1 for a projector, so comparing nodes is enough
    return v.exact().p == v1.p;
}

void DwSimulation::printState(const QState &v) const {
    stateOutput::printVector(v.exact(), nqubits,
                             [](const vEdge &e, std::size_t q) { return e.p && e.p->var == static_cast<int>(q); },
                             [&](const std::string &path) {
                                 std::cout << dd->vectorEntry(v.exact(), basisToBits(path)).toString();
                             });
}

std::vector<bool> DwSimulation::basisToBits(const std::string &basis) const {
    if (basis.size() != nqubits) {
        throw std::runtime_error("Error: basis string must have exactly " + std::to_string(nqubits) + " bits");
    }
    std::vector<bool> bits(nqubits, false);
    for (std::size_t j = 0; j < nqubits; j++) {
        if (basis[j] != '0' && basis[j] != '1') {
            throw std::runtime_error("Error: basis string must consist of 0s and 1s");
        }
        // Both backends read basis[j] as position j in the sorted qubit map.
        bits[j] = basis[j] == '1';
    }
    return bits;
}

std::string DwSimulation::basisProb(const QState &v, const std::string &basis) const {
    std::vector<bool> bits;
    try {
        bits = basisToBits(basis);
    } catch (const std::exception &e) {
        return e.what();
    }
    auto amp = dd->vectorEntry(v.exact(), bits);
    auto norm = dd->innerProduct(v.exact(), v.exact());
    auto p = amp.normSquared() * norm.inverse();
    std::ostringstream os;
    os << p.toString() << " (approx. " << static_cast<double>(p.toComplexFloat().real()) << ")";
    return os.str();
}

std::string DwSimulation::basisAmplitude(const QState &v, const std::string &basis) const {
    std::vector<bool> bits;
    try {
        bits = basisToBits(basis);
    } catch (const std::exception &e) {
        return e.what();
    }
    auto amp = dd->vectorEntry(v.exact(), bits);
    auto norm = dd->innerProduct(v.exact(), v.exact());
    std::ostringstream os;
    os << amp.toString() << " (of unnormalized state; squared norm = " << norm.toString() << ")";
    return os.str();
}

void DwSimulation::dump() {
    for (auto &qVar: qVarMap) {
        std::cout << Token::name(qVar.first) << " -> " << qVar.second << std::endl;
    }
    for (auto &refQVar: revQVarMap) {
        std::cout << refQVar.first << " -> " << refQVar.second << std::endl;
    }
    for (auto &qVarVal: initStateMap) {
        std::cout << revQVarMap.at(qVarVal.first) << " -> " << std::endl;
        dd->printVector(qVarVal.second);
    }
    std::cout << "Initial state: " << std::endl;
    dd->printVector(initialState);
    std::cout << "Projectors " << std::endl;
    for (auto &projector: projectorMap) {
        std::cout << "Property: " << std::endl;
        projector.first->dump(true);
        dd->printMatrix(projector.second);
    }
}
