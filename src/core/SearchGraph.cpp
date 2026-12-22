//
// Created by CanhDo on 2025/06/07.
//

#include "core/SearchGraph.hpp"
#include "ast/AssignStmNode.hpp"
#include "core/ClassicalError.hpp"
#include "core/ClassicalEval.hpp"
#include "core/EndlessLoopCheck.hpp"
#include "core/Token.hpp"
#include "core/global.hpp"
#include "utility/Tty.hpp"
#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace {
    // the element a qubit refers to on the classical state c
    int elementOf(const QVarExpNode *ref, const CState &c) {
        if (ref->getIndex() == nullptr) {
            return 0;
        }
        auto *var = ref->getVar();
        const int index = classical::eval(ref->getIndex(), c);
        if (index < 0 || index >= var->getArraySize()) {
            throw ClassicalError("Index " + std::to_string(index) + " is out of range for " +
                                 Token::name(var->getName()) + " (size " + std::to_string(var->getArraySize()) + ")");
        }
        return index;
    }

    // the name of an element, as in q0 or q[2]
    std::string elementName(const VarSymbol *var, int element) {
        std::string name = Token::name(var->getName());
        if (var->isArray()) {
            name += "[" + std::to_string(element) + "]";
        }
        return name;
    }
}// namespace

SearchGraph::~SearchGraph() {
    for (auto state: seenStates) {
        delete state;
    }
    seenStates.clear();
    stateTab.clear();
}

void SearchGraph::buildInitialState() {
    std::vector<int> initialValues(currentProg->cStateSize(), 0);
    for (auto *var: currentProg->getCVars()) {
        const auto &values = var->getInitValues();
        std::copy(values.begin(), values.end(), initialValues.begin() + var->getSlot());
    }
    auto *initialState = new State(getCfg().entry(), cStateTab.intern(initialValues), ddSim->getInitialState());
    assert(seenStates.empty());
    makeState(initialState);
}

void SearchGraph::handleInCache(int currStateId, int nextStateId) {
}

void SearchGraph::procState(State *currentState, const Timer &timer) {
    const auto &loc = getCfg().at(currentState->pc);
    try {
        switch (loc.kind) {
            case ControlFlowGraph::Kind::HALT:
                return;
            case ControlFlowGraph::Kind::SKIP:
                procSkipStm(loc, currentState, timer);
                break;
            case ControlFlowGraph::Kind::UNITARY:
                procUnitaryStm(loc, currentState, timer);
                break;
            case ControlFlowGraph::Kind::ASSIGN:
                procAssignStm(loc, currentState, timer);
                break;
            case ControlFlowGraph::Kind::MEASURE:
                procMeasureStm(loc, currentState, timer);
                break;
            case ControlFlowGraph::Kind::BRANCH:
                procBranchStm(loc, currentState, timer);
                break;
            case ControlFlowGraph::Kind::CBRANCH:
                procCBranchStm(loc, currentState, timer);
                break;
            case ControlFlowGraph::Kind::ATOMIC:
                procAtomicStm(loc, currentState, timer);
                break;
        }
    } catch (ClassicalError &e) {
        e.setStateNr(currentState->stateNr);
        throw;
    }
}

void SearchGraph::procSkipStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    auto [newState, inCache] = makeState(new State(loc.next[0], currentState->classical, currentState->current,
                                                   currentState->stateNr, currentState->depth + 1));
    currentState->nextStates.push_back(std::make_pair(newState->stateNr, 1));
    if (!inCache) {
        checkState(newState, timer);
    } else {
        handleInCache(currentState->stateNr, newState->stateNr);
    }
}

std::vector<qc::Qubit> SearchGraph::gateQubits(UnitaryStmNode *gate, StmNode *stm, const CState &c) const {
    try {
        std::vector<qc::Qubit> qubits;
        for (auto *ref: gate->getOperands()) {
            const int element = elementOf(ref, c);
            const auto qubit = ddSim->getQubit(ref->getVar(), element);
            if (std::find(qubits.begin(), qubits.end(), qubit) != qubits.end()) {
                throw ClassicalError("Qubit " + elementName(ref->getVar(), element) + " is used twice");
            }
            qubits.push_back(qubit);
        }
        return qubits;
    } catch (ClassicalError &e) {
        e.setStm(stm);
        throw;
    }
}

qc::Qubit SearchGraph::measuredQubit(MeasExpNode *meas, StmNode *stm, const CState &c) const {
    try {
        auto *ref = meas->getQubit();
        return ddSim->getQubit(ref->getVar(), elementOf(ref, c));
    } catch (ClassicalError &e) {
        e.setStm(stm);
        throw;
    }
}

void SearchGraph::procUnitaryStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    auto v = currentState->current;
    auto v1 = ddSim->applyGate(loc.gate, gateQubits(loc.gate, loc.stm, currentState->classical), v);
    if (ddSim->isUnreferenced(v1)) {
        ddSim->incRef(v1);
    }
    auto [newState, inCache] = makeState(new State(loc.next[0], currentState->classical, v1, currentState->stateNr,
                                                   currentState->depth + 1));
    currentState->nextStates.push_back(std::make_pair(newState->stateNr, 1));
    if (!inCache) {
        checkState(newState, timer);
    } else {
        handleInCache(currentState->stateNr, newState->stateNr);
    }
}

void SearchGraph::procAssignStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    auto cState = classical::assign(loc.assign, currentState->classical, cStateTab);
    auto [newState, inCache] = makeState(new State(loc.next[0], cState, currentState->current,
                                                   currentState->stateNr, currentState->depth + 1));
    currentState->nextStates.push_back(std::make_pair(newState->stateNr, 1));
    if (!inCache) {
        checkState(newState, timer);
    } else {
        handleInCache(currentState->stateNr, newState->stateNr);
    }
}

void SearchGraph::procMeasureStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    auto cState1 = classical::storeOutcome(loc.measAssign, currentState->classical, 1, cStateTab);
    auto cState0 = classical::storeOutcome(loc.measAssign, currentState->classical, 0, cStateTab);
    const auto qubit = measuredQubit(loc.measAssign->getMeas(), loc.stm, currentState->classical);
    auto [v0, pZero, v1, pOne] = ddSim->measureWithProb(qubit, currentState->current);
    procCondBranch(currentState, loc.next[0], cState1, v1, pOne, 1, timer);
    procCondBranch(currentState, loc.next[0], cState0, v0, pZero, 0, timer);
}

void SearchGraph::procBranchStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    const auto qubit = measuredQubit(loc.meas, loc.stm, currentState->classical);
    auto [v0, pZero, v1, pOne] = ddSim->measureWithProb(qubit, currentState->current);
    procCondBranch(currentState, loc.next[1], currentState->classical, v1, pOne, 1, timer);
    procCondBranch(currentState, loc.next[0], currentState->classical, v0, pZero, 0, timer);
}

void SearchGraph::procCBranchStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    const int next = loc.next[classical::holds(loc.stm, loc.cond, currentState->classical) ? 1 : 0];
    auto [newState, inCache] = makeState(new State(next, currentState->classical, currentState->current,
                                                   currentState->stateNr, currentState->depth + 1));
    currentState->nextStates.push_back(std::make_pair(newState->stateNr, 1));
    if (!inCache) {
        checkState(newState, timer);
    } else {
        handleInCache(currentState->stateNr, newState->stateNr);
    }
}

void SearchGraph::procAtomicStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer) {
    const auto &cfg = getCfg();
    const int self = currentState->pc;
    auto values = currentState->classical.values();
    auto v = currentState->current;
    ddSim->incRef(v);
    EndlessLoopCheck loopCheck;
    for (int pc = self + 1; pc != self;) {
        const auto &inner = cfg.at(pc);
        switch (inner.kind) {
            case ControlFlowGraph::Kind::SKIP:
                pc = inner.next[0];
                break;
            case ControlFlowGraph::Kind::UNITARY: {
                auto v1 = ddSim->applyGate(inner.gate, gateQubits(inner.gate, inner.stm, CState(&values)), v);
                ddSim->decRef(v);
                ddSim->incRef(v1);
                ddSim->garbageCollect();
                v = v1;
                pc = inner.next[0];
                break;
            }
            case ControlFlowGraph::Kind::ASSIGN:
                classical::assignInPlace(inner.assign, values);
                pc = inner.next[0];
                break;
            case ControlFlowGraph::Kind::CBRANCH:
                loopCheck.visit(cfg, pc, values);
                pc = inner.next[classical::holds(inner.stm, inner.cond, CState(&values)) ? 1 : 0];
                break;
            default:
                throw std::logic_error("Unexpected statement in an atomic statement");
        }
    }
    ddSim->garbageCollect(true);
    auto cState = cStateTab.intern(values);
    auto [newState, inCache] = makeState(new State(loc.next[0], cState, v, currentState->stateNr,
                                                   currentState->depth + 1));
    currentState->nextStates.push_back(std::make_pair(newState->stateNr, 1));
    if (!inCache) {
        checkState(newState, timer);
    } else {
        handleInCache(currentState->stateNr, newState->stateNr);
    }
}

void SearchGraph::procCondBranch(State *currentState, int nextLoc, CState cState, QState &v, const Prob &prob,
                                 int outcome, const Timer &timer) {
    if (prob.isZero() || v.isZeroTerminal()) {
        return;
    }
    if (!checkSearchCondition()) {
        skippedBranch = {currentState->stateNr, prob};
        return;
    }
    if (ddSim->isUnreferenced(v)) {
        ddSim->incRef(v);
    }
    auto [newState, inCache] = makeState(new StateWithOutcome(nextLoc, cState, v,
                                                              currentState->stateNr, currentState->depth + 1,
                                                              outcome));
    currentState->nextStates.push_back(std::make_pair(newState->stateNr, prob));
    if (!inCache) {
        checkState(newState, timer);
    } else {
        handleInCache(currentState->stateNr, newState->stateNr);
    }
}

bool SearchGraph::isFinalState(const State *s) const {
    return s->pc == getCfg().halt();
}

const ControlFlowGraph &SearchGraph::getCfg() const {
    return currentProg->getCfg();
}

void SearchGraph::showPath(int stateNr) const {
    if (stateNr >= seenStates.size()) {
        std::cout << Tty(Tty::RED) << "Error: State ID is invalid" << Tty(Tty::RESET) << std::endl;
        return;
    }
    std::vector<const State *> path;
    for (int id = stateNr; id != -1; id = seenStates.at(id)->parent) {
        path.push_back(seenStates.at(id));
    }
    std::reverse(path.begin(), path.end());
    for (std::size_t i = 0; i < path.size(); i++) {
        const auto *s = path[i];
        if (s->hasOutcome()) {
            std::cout << "(with measurement result: " << s->getOutcome() << ")\n";
        }
        std::cout << "state " << s->stateNr << ", ";
        printClassicalState(s->classical);
        std::cout << "quantum state:\n";
        ddSim->printState(s->current);
        if (i + 1 < path.size()) {
            std::cout << "===[ ";
            getCfg().at(s->pc).stm->info();
            std::cout << " ]===>\n";
        }
    }
}

void SearchGraph::showState(int stateNr) const {
    if (stateNr >= seenStates.size()) {
        std::cout << Tty(Tty::RED) << "Error: State ID is invalid" << Tty(Tty::RESET) << std::endl;
        return;
    }
    auto s = seenStates.at(stateNr);
    if (s == nullptr) {
        return;
    }
    std::cout << "state " << s->stateNr << ", ";
    printClassicalState(s->classical);
    std::cout << "quantum state:\n";
    ddSim->printState(s->current);
}

void SearchGraph::showBasisInfo(int stateNr, std::string basis, bool isProb) const {
    if (stateNr >= seenStates.size()) {
        std::cout << Tty(Tty::RED) << "Error: State ID is invalid" << Tty(Tty::RESET) << std::endl;
        return;
    }
    auto s = seenStates.at(stateNr);
    if (s == nullptr) {
        return;
    }
    if (isProb) {
        std::cout << Tty(Tty::YELLOW) << "Probability of basis state |" << basis << "> in state " << stateNr << " is "<< ddSim->basisProb(s->current, basis) << Tty(Tty::RESET) << std::endl;
    } else {
        std::cout << Tty(Tty::YELLOW) << "Amplitude of basis state |" << basis << "> in state " << stateNr << " is "<< ddSim->basisAmplitude(s->current, basis) << Tty(Tty::RESET) << std::endl;
    }
}

void SearchGraph::printState(State *s, bool recursive) const {
    if (s == nullptr) {
        return;
    }
    std::cout << "-------------------\n";
    std::cout << "[State ID]: " << s->stateNr << "\n";
    std::cout << "[Parent State ID]: " << s->parent << "\n";
    std::cout << "[Program Counter]: ";
    if (isFinalState(s)) {
        std::cout << "End" << std::endl;
    } else {
        getCfg().at(s->pc).stm->dump(false);
    }
    std::cout << "[Depth]: " << s->depth << "\n";
    printClassicalState(s->classical);
    std::cout << "[Quantum State]: \n";
    ddSim->printState(s->current);
    std::cout << "[Next States]: ";
    for (auto [i, prob] : s->nextStates) {
        std::cout << i << " ";
    }
    std::cout << "\n";
    if (recursive) {
        for (auto [i, prob]: s->nextStates) {
            if (i <= s->stateNr) {
                // do not print backward states
                std::cout << "Backward state detected\n";
                continue;
            };
            printState(seenStates.at(i));
        }
    }
}

void SearchGraph::printClassicalState(const CState &c) const {
    if (!currentProg->hasCVars()) {
        return;
    }
    std::cout << "classical state: ";
    bool first = true;
    for (auto *var: currentProg->getCVars()) {
        std::cout << (first ? "" : ", ") << Token::name(var->getName()) << " = ";
        first = false;
        const auto slot = static_cast<std::size_t>(var->getSlot());
        if (!var->isArray()) {
            std::cout << c.get(slot);
            continue;
        }
        std::cout << "{";
        for (int i = 0; i < var->getArraySize(); i++) {
            std::cout << (i == 0 ? "" : ", ") << c.get(slot + i);
        }
        std::cout << "}";
    }
    std::cout << "\n";
}

std::pair<SearchGraph::State *, bool> SearchGraph::makeState(State *s) {
    auto it = stateTab.find(s);
    if (it != stateTab.end()) {
        // std::cout << "Found state in cache, then delete the newly created state\n";
        delete s;
        return {seenStates[it->second], true};
    }
    s->stateNr = seenStates.size();
    stateTab[s] = s->stateNr;
    seenStates.push_back(s);
    return {s, false};
}

std::vector<SearchGraph::State *> &SearchGraph::getSeenStates() {
    return seenStates;
}

const SyntaxProg *SearchGraph::getProg() const {
    return currentProg;
}
