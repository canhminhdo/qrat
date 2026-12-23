//
// Created by CanhDo on 2024/12/18.
//

#include "core/StateTransitionGraph.hpp"
#include "ast/CondExpNode.hpp"
#include "core/global.hpp"
#include "core/ExactScc.hpp"
#include "core/IntervalIteration.hpp"
#include "core/QualitativeReachability.hpp"
#include "Configuration.hpp"
#include <iomanip>
#include <limits>
#include <sstream>

StateTransitionGraph::StateTransitionGraph(SyntaxProg *currentProg, SimulationBase *ddSim, ExpNode *propExp,
                                           Search::Type type, int numSols, int maxDepth, bool probMode) {
    this->currentProg = currentProg;
    this->ddSim = ddSim;
    this->propExp = propExp;
    this->searchType = type;
    this->numSols = numSols;
    this->depthBound = maxDepth;
    this->probMod = probMode;
    this->ddSim->initProperty(propExp);
}

void StateTransitionGraph::handleInCache(int currStateId, int nextStateId) {
    if (probMod) {
        seenStates.at(nextStateId)->otherParents.push_back(currStateId);
    }
}

void StateTransitionGraph::search() {
    if (probMod) {
        DEBUG(
            std::cout << "Building state transition graph ...\n";
        )
    }
    Timer timer(true);
    buildInitialState();
    solutionCount = 0;
    int savedStateId = 0;
    if (isArrowStar(searchType) || isArrowExclamation(searchType)) {
        checkState(seenStates.at(0), timer);
    } else {
        // =>+ and =>1 exclude only the zero-step visit. Keep the root for paths and
        // probability solving, but let the first return create a normal cached state.
        stateTab.erase(seenStates.at(0));
    }
    while (solutionCount < numSols && savedStateId < seenStates.size()) {
        State *currentState = seenStates.at(savedStateId);
        if (currentState->depth >= depthBound || (isArrowOne(searchType) && currentState->depth >= 1)) {
            break;
        }
        procState(currentState, timer);
        savedStateId++;
    }
    if (probMod) {
        if (!ddSim->isExact()) {
            solveByIntervalIteration();
        } else if (Configuration::exactSolver == Configuration::ExactSolver::SCC) {
            const auto result = reachability::exactScc(seenStates, targetStates, skippedBranch);
            std::cout << "\nResult: " << result.toString() << " (approx. " << result.toComplexDouble().real() << ")" << std::endl;
        } else {
            exactGaussianElimination();
        }
    }
    printExploredStates(timer);
    timer.stop();
}

bool StateTransitionGraph::checkSearchCondition() {
    return solutionCount < numSols;
}

void StateTransitionGraph::checkState(State *s, const Timer &timer) {
    if (isArrowExclamation(searchType)) {
        if (!isFinalState(s))
            return;
    }
    if (ddSim->test(s->current, propExp)) {
        solutionCount++;
        if (probMod) {
            targetStates.insert(s->stateNr);
        } else {
            printSearchTiming(s, timer);
        }
    }
}

void StateTransitionGraph::printExploredStates(const Timer &timer) const {
    if (solutionCount != 0 && solutionCount >= numSols)
        return;
    std::cout << "\n";
    if (!probMod) {
        solutionCount == 0 ? std::cout << "No solution.\n" : std::cout << "No more solutions.\n";
    }
    std::cout << "states: " << seenStates.size();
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

void StateTransitionGraph::printCommand() {
    if (Configuration::systemMode == LOADING_FILE_MODE) {
        std::cout << "==========================================\n";
    }
    std::cout << (probMod ? "psearch " : "search ");
    if (numSols != UNBOUNDED || depthBound != UNBOUNDED) {
        std::cout << "[";
        if (numSols != UNBOUNDED) {
            std::cout << numSols;
        }
        if (depthBound != UNBOUNDED) {
            std::cout << ", " << depthBound;
        }
        std::cout << "] ";
    }
    std::cout << "in " << Token::name(currentProg->getName());
    std::cout << " with " << getSearchType(searchType) << " such that ";
    propExp->info();
    std::cout << " ." << std::endl;
}

void StateTransitionGraph::printSearchTiming(State *s, const Timer &timer) const {
    if (probMod)
        return;
    std::cout << "\n";
    std::cout << "Solution " << solutionCount << " (state " << s->stateNr << ")\n";
    std::cout << "states: " << seenStates.size();
    if (Configuration::showTiming) {
        Int64 real;
        Int64 virt;
        Int64 prof;
        if (timer.getTimes(real, virt, prof)) {
            std::cout << " in " << prof / 1000 << "ms cpu (" << real / 1000 << "ms real)";
        }
    }
    std::cout << "\n";
    printClassicalState(s->classical);
    std::cout << "quantum state: \n";
    ddSim->printState(s->current);
    std::cout.flush();
}

void StateTransitionGraph::dump() const {
    std::cout << "Initial state: \n";
    ddSim->printState(ddSim->getInitialState());
    std::cout << "Property: \n";
    propExp->dump();
    std::cout << "Search type: " << getSearchType(searchType) << "\n";
    std::cout << "Solution bound: ";
    if (numSols == UNBOUNDED) {
        std::cout << "unbounded\n";
    } else {
        std::cout << numSols << "\n";
    }
    std::cout << "Depth bound: ";
    if (depthBound == UNBOUNDED) {
        std::cout << "unbounded\n";
    } else {
        std::cout << depthBound << "\n";
    }
    // std::cout << "State Transition Graph\n";
    // std::cout << "-------------------\n";
    // if (seenStates.size() != 0) {
    //     printState(seenStates[0]);
    // }
}

void StateTransitionGraph::solveByIntervalIteration() const {
    DEBUG(
        std::cout << "Running interval iteration with Gauss–Seidel method for probabilistic state transition graph...\n";
    );
    using reachability::Status;
    const auto result = reachability::intervalIteration(seenStates, targetStates, skippedBranch);
    if (result.status == Status::InvalidModel) {
        std::cout << "\nError: Invalid transition probabilities in the explored graph.\n";
        return;
    }
    const auto [lower, upper] = result.bounds;
    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<double>::max_digits10);
    if (result.status != Status::Converged) {
        const char *reason = result.status == Status::IterationLimit ? "iteration limit" : "no further progress";
        output << "\nWarning: Interval iteration did not converge after " << result.sweeps
               << " Gauss-Seidel sweeps (" << reason << ").\n"
               << "Probability bounds for the explored graph: [" << lower << ", " << upper << "]\n";
    } else {
        if (Configuration::showTiming) {
            output << "\nGauss-Seidel sweeps: " << result.sweeps
                   << "\nProbability bounds for the explored graph: [" << lower << ", " << upper << "]\n";
        }
        const double midpoint = (lower + upper) / 2;
        // Keep the printed midpoint inside the displayed bounds. In compact
        // output retain full precision near one to preserve small failure probabilities.
        if (!Configuration::showTiming && midpoint < 1 - reachability::defaultTolerance) {
            output << std::setprecision(11);
        }
        output << "\nResult: " << midpoint << "\n";
    }
    std::cout << output.str() << std::flush;
}

void StateTransitionGraph::exactGaussianElimination() {
    DEBUG(
        std::cout << "Running exact Gaussian elimination for probabilistic state transition graph...\n";
    );
    using Dw = dd::exact::Dw;
    using reachability::StateClass;
    const auto [classes, unknowns] = reachability::qualitativePreprocessing(seenStates, targetStates, skippedBranch);
    Dw result = Dw::zero();
    if (classes.front() == StateClass::One) {
        result = Dw::one();
    } else if (classes.front() == StateClass::Unknown) {
        std::unordered_map<int, std::size_t> pos;
        for (std::size_t i = 0; i < unknowns.size(); i++) {
            pos[unknowns[i]] = i;
        }
        const auto n = unknowns.size();
        // augmented system (I - A) x = b
        std::vector<std::vector<Dw>> mat(n, std::vector<Dw>(n + 1, Dw::zero()));
        for (std::size_t i = 0; i < n; i++) {
            mat[i][i] = Dw::one();
            auto *state = seenStates.at(unknowns[i]);
            for (const auto &[nextStateId, prob]: state->nextStates) {
                if (classes[nextStateId] == StateClass::One) {
                    mat[i][n] += prob.exactValue();
                } else if (classes[nextStateId] == StateClass::Unknown) {
                    mat[i][pos.at(nextStateId)] -= prob.exactValue();
                }
            }
        }
        // forward elimination with first-nonzero pivoting
        for (std::size_t k = 0; k < n; k++) {
            std::size_t pivot = k;
            while (pivot < n && mat[pivot][k].isZero()) {
                pivot++;
            }
            if (pivot == n) {
                throw std::runtime_error("Exact Gaussian elimination: singular system");
            }
            std::swap(mat[k], mat[pivot]);
            auto inv = mat[k][k].inverse();
            for (std::size_t j = k; j <= n; j++) {
                mat[k][j] *= inv;
            }
            for (std::size_t r = k + 1; r < n; r++) {
                if (mat[r][k].isZero()) {
                    continue;
                }
                auto factor = mat[r][k];
                for (std::size_t j = k; j <= n; j++) {
                    mat[r][j] -= factor * mat[k][j];
                }
            }
        }
        // back substitution (diagonal is 1 after scaling)
        std::vector<Dw> x(n, Dw::zero());
        for (std::size_t k = n; k-- > 0;) {
            auto val = mat[k][n];
            for (std::size_t j = k + 1; j < n; j++) {
                val -= mat[k][j] * x[j];
            }
            x[k] = val;
        }
        result = x[pos.at(0)];
    }
    std::cout << "\nResult: " << result.toString() << " (approx. " << result.toComplexDouble().real() << ")" << std::endl;
}
