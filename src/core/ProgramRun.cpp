//
// Created by CanhDo on 2026/12/18.
//

#include "core/ProgramRun.hpp"
#include "Configuration.hpp"
#include "core/ClassicalError.hpp"
#include "core/ClassicalEval.hpp"
#include "core/EndlessLoopCheck.hpp"
#include "core/Token.hpp"
#include "utility/Tty.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

ProgramRun::ProgramRun(SyntaxProg *currentProg, SimulationBase *ddSim, std::mt19937_64 &rng) : rng{rng} {
    this->currentProg = currentProg;
    this->ddSim = ddSim;
}

void ProgramRun::search() {
    Timer timer(true);
    const auto &cfg = getCfg();
    int pc = cfg.entry();
    // build the classical initial state vector
    std::vector<int> values(currentProg->cStateSize(), 0);
    for (auto *var: currentProg->getCVars()) {
        const auto &init = var->getInitValues();
        std::copy(init.begin(), init.end(), values.begin() + var->getSlot());
    }
    QState v = ddSim->getInitialState();
    ddSim->incRef(v);
    try {
        while (pc != cfg.halt()) {
            pc = step(pc, values, v);
        }
    } catch (ClassicalError &e) {
        // the state before the failing step
        keepState(pc, values, v);
        e.setStateNr(0);
        throw;
    } catch (const std::exception &e) {
        keepState(pc, values, v);
        std::cout << Tty(Tty::RED) << "Error: " << e.what() << " at state 0" << Tty(Tty::RESET) << std::endl;
        return;
    }
    keepState(pc, values, v);
    printExploredStates(timer);
    timer.stop();
}

int ProgramRun::step(int pc, std::vector<int> &values, QState &v) {
    const auto &loc = getCfg().at(pc);
    switch (loc.kind) {
        case ControlFlowGraph::Kind::HALT:
            return pc;
        case ControlFlowGraph::Kind::SKIP:
            return loc.next[0];
        case ControlFlowGraph::Kind::UNITARY:
            moveTo(v, ddSim->applyGate(loc.gate, gateQubits(loc.gate, loc.stm, CState(&values)), v));
            return loc.next[0];
        case ControlFlowGraph::Kind::ASSIGN:
            classical::assignInPlace(loc.assign, values);
            return loc.next[0];
        case ControlFlowGraph::Kind::MEASURE: {
            const auto qubit = measuredQubit(loc.measAssign->getMeas(), loc.stm, CState(&values));
            auto [v0, pZero, v1, pOne] = ddSim->measureWithProb(qubit, v);
            const int outcome = drawOutcome(pZero, pOne);
            classical::storeOutcomeInPlace(loc.measAssign, values, outcome);
            moveTo(v, ddSim->dropGlobalFactor(outcome == 1 ? v1 : v0));
            return loc.next[0];
        }
        case ControlFlowGraph::Kind::BRANCH: {
            const auto qubit = measuredQubit(loc.meas, loc.stm, CState(&values));
            auto [v0, pZero, v1, pOne] = ddSim->measureWithProb(qubit, v);
            const int outcome = drawOutcome(pZero, pOne);
            moveTo(v, ddSim->dropGlobalFactor(outcome == 1 ? v1 : v0));
            return loc.next[outcome];
        }
        case ControlFlowGraph::Kind::CBRANCH:
            return loc.next[classical::holds(loc.stm, loc.cond, CState(&values)) ? 1 : 0];
        case ControlFlowGraph::Kind::ATOMIC:
            return stepAtomic(pc, values, v);
    }
    throw std::logic_error("Unexpected location kind");
}

int ProgramRun::stepAtomic(int pc, std::vector<int> &values, QState &v) {
    const auto &cfg = getCfg();
    auto bodyValues = values;
    QState w = v;
    ddSim->incRef(w);
    EndlessLoopCheck loopCheck;
    try {
        for (int inner = pc + 1; inner != pc;) {
            const auto &loc = cfg.at(inner);
            switch (loc.kind) {
                case ControlFlowGraph::Kind::SKIP:
                    inner = loc.next[0];
                    break;
                case ControlFlowGraph::Kind::UNITARY:
                    moveTo(w, ddSim->applyGate(loc.gate, gateQubits(loc.gate, loc.stm, CState(&bodyValues)), w));
                    inner = loc.next[0];
                    break;
                case ControlFlowGraph::Kind::ASSIGN:
                    classical::assignInPlace(loc.assign, bodyValues);
                    inner = loc.next[0];
                    break;
                case ControlFlowGraph::Kind::CBRANCH:
                    loopCheck.visit(cfg, inner, bodyValues);
                    inner = loc.next[classical::holds(loc.stm, loc.cond, CState(&bodyValues)) ? 1 : 0];
                    break;
                default:
                    throw std::logic_error("Unexpected statement in an atomic statement");
            }
        }
    } catch (...) {
        ddSim->decRef(w);
        throw;
    }
    values = std::move(bodyValues);
    moveTo(v, w);
    ddSim->decRef(w);
    return cfg.at(pc).next[0];
}

int ProgramRun::drawOutcome(const Prob &pZero, const Prob &pOne) {
    const double p0 = pZero.approx();
    const double p1 = pOne.approx();
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(rng) < p0 / (p0 + p1) ? 0 : 1;
}

void ProgramRun::moveTo(QState &v, const QState &next) {
    ddSim->incRef(next);
    ddSim->decRef(v);
    v = next;
    ddSim->garbageCollect();
}

void ProgramRun::keepState(int pc, const std::vector<int> &values, const QState &v) {
    makeState(new State(pc, cStateTab.intern(values), v));
}

bool ProgramRun::checkSearchCondition() {
    return true;
}

void ProgramRun::checkState(State *s, const Timer &timer) {
}

void ProgramRun::printExploredStates(const Timer &timer) const {
    std::cout << "\nFinal state (state 0)";
    if (Configuration::showTiming) {
        Int64 real;
        Int64 virt;
        Int64 prof;
        if (timer.getTimes(real, virt, prof)) {
            std::cout << " in " << prof / 1000 << "ms cpu (" << real / 1000 << "ms real)";
        }
    }
    std::cout << std::endl;
}

void ProgramRun::printCommand() {
    if (Configuration::systemMode == LOADING_FILE_MODE) {
        std::cout << "==========================================\n";
    }
    std::cout << "run in " << Token::name(currentProg->getName()) << " ." << std::endl;
}

void ProgramRun::dump() const {
    if (!seenStates.empty()) {
        showState(0);
    }
}
