//
// Created by CanhDo on 2025/06/07.
//

#ifndef BASEGRAPH_HPP
#define BASEGRAPH_HPP

#include "ast/CondStmNode.hpp"
#include "ast/SkipStmNode.hpp"
#include "ast/StmNode.hpp"
#include "ast/WhileStmNode.hpp"
#include "core/CStateTable.hpp"
#include "core/ControlFlowGraph.hpp"
#include "dd/SimulationBase.hpp"
#include "utility/HashUtil.hpp"
#include "utility/Prob.hpp"
#include "utility/Timer.hpp"
#include <ast/AtomicStmNode.hpp>

class SearchGraph {
public:
    virtual ~SearchGraph();

    // A search state is (program counter, classical state, quantum state).
    struct State {
        int stateNr;
        int pc;              // program counter
        CState classical{};  // current classical state
        QState current{};    // current quantum state
        int parent;
        vector<int> otherParents; // other parents of this state;
        std::vector<std::pair<int, Prob>> nextStates;
        int depth{0};

        State(int pc, CState classical, QState current, int parent = -1, int depth = 0)
            : pc{pc}, classical{classical}, current{std::move(current)}, parent{parent}, depth{depth} {
        }

        virtual ~State() = default;

        virtual bool hasOutcome() const {
            return false;
        }

        virtual int getOutcome() const {
            throw std::runtime_error("No outcome available");
        }
    };

    struct StateWithOutcome : public State {
        int outcome{0};

        StateWithOutcome(int pc, CState classical, QState current, int parent = -1, int depth = 0, int outcome = 0)
            : State(pc, classical, std::move(current), parent, depth), outcome{outcome} {
        }

        bool hasOutcome() const override {
            return true;
        }
        int getOutcome() const override {
            return outcome;
        }
    };

    // A solution limit can stop the search between the two measurement outcomes.
    struct SkippedBranch {
        int source{-1};
        Prob probability{};
    };

    struct StateHash {
        std::size_t operator()(const State *s) const {
            auto hash = HashUtil::combinedHash(std::hash<int>()(s->pc),
                                               std::hash<const void *>()(s->classical.node()));
            return HashUtil::combinedHash(hash, std::hash<const void *>()(s->current.node()));
        }
    };

    struct StateEqual {
        bool operator()(const State *lhs, const State *rhs) const {
            return lhs->pc == rhs->pc && lhs->classical.node() == rhs->classical.node() &&
                   lhs->current.node() == rhs->current.node();
        }
    };

    void buildInitialState();

    virtual void search() = 0;

    virtual void handleInCache(int currStateId, int nextStateId);

    virtual bool checkSearchCondition() = 0;

    void procState(State *currentState, const Timer &timer);

    void procSkipStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procUnitaryStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procAssignStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procMeasureStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procBranchStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procCBranchStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procAtomicStm(const ControlFlowGraph::Location &loc, State *currentState, const Timer &timer);

    void procCondBranch(State *currentState, int nextLoc, CState cState, QState &v, const Prob &prob, int outcome,
                        const Timer &timer);

    bool isFinalState(const State *s) const;

    void showPath(int stateNr) const;

    void showState(int stateNr) const;

    void showBasisInfo(int stateNr, std::string prob, bool isProb = true) const;

    void printState(State *s, bool recursive = true) const;

    void printClassicalState(const CState &c) const;

    std::pair<State *, bool> makeState(State *s);

    virtual void checkState(State *s, const Timer &timer) = 0;

    virtual void printCommand() = 0;

    virtual void printExploredStates(const Timer &timer) const = 0;

    virtual void dump() const = 0;

    std::vector<State *> &getSeenStates();

    const SyntaxProg *getProg() const;

protected:
    // the control-flow graph of the program being searched
    const ControlFlowGraph &getCfg() const;

    // the qubits of the gate, its controls then its targets, with each index evaluated on c
    std::vector<qc::Qubit> gateQubits(UnitaryStmNode *gate, StmNode *stm, const CState &c) const;

    // the qubit the measurement measures, with its index evaluated on c
    qc::Qubit measuredQubit(MeasExpNode *meas, StmNode *stm, const CState &c) const;

    // for analysis
    std::unordered_map<State *, int, StateHash, StateEqual> stateTab;
    std::vector<State *> seenStates;
    SkippedBranch skippedBranch;
    // the classical stores of the states
    CStateTable cStateTab;

    SyntaxProg *currentProg;
    SimulationBase *ddSim;
};

#endif//BASEGRAPH_HPP
