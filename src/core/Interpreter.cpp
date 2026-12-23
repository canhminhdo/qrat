//
// Created by CanhDo on 2024/11/15.
//

#include "core/Interpreter.hpp"

#include <Configuration.hpp>

#include "dd/mqt/DDSimulation.hpp"
#include "dd/exact/DwSimulation.hpp"
#include "model/DTMC.hpp"
#include "model/PrismRunner.hpp"
#include "utility/Tty.hpp"
#include <core/StateSpaceGraph.hpp>
#include <iostream>
#include "model/RunnerFactory.hpp"
#include "dd/SimulationFactory.hpp"
#include "core/ClassicalError.hpp"
#include "core/ProgramRun.hpp"
#include <algorithm>
#include <array>
#include <exception>
#include <random>

void Interpreter::setCurrentProg(Token progName) {
    currentProg = new SyntaxProg(progName);
}

SyntaxProg *Interpreter::getCurrentProg() const {
    return currentProg;
}

void Interpreter::discardCurrentProg() {
    const bool saved = std::any_of(savedProgs.begin(), savedProgs.end(),
                                   [this](const auto &entry) { return entry.second == currentProg; });
    if (!saved) {
        delete currentProg;
    }
    currentProg = nullptr;
}

const SyntaxProg *Interpreter::getSearchedProg() const {
    return graphSearch != nullptr ? graphSearch->getProg() : nullptr;
}

bool Interpreter::existProg(Token progName) {
    auto savedProg = savedProgs.find(progName.code());
    if (savedProg == savedProgs.end()) {
        return false;
    }
    currentProg = savedProg->second;
    return true;
}

void Interpreter::initDDSimulation() {
    if (currentProg) {
        try {
            ddSim = SimulationFactory::create(currentProg);
        } catch (const std::exception &e) {
            std::cout << Tty(Tty::RED) << e.what() << Tty(Tty::RESET) << std::endl;
            ddSim = nullptr;
        }
    } else {
        std::cerr << "Error: No program to simulate" << std::endl;
    }
}

void Interpreter::initGraphSearch(ExpNode *propExp, Search::Type type, int numSols, int maxDepth, bool probMode) {
    try {
        graphSearch = new StateTransitionGraph(currentProg, ddSim, propExp, type, numSols, maxDepth, probMode);
    } catch (const std::exception &e) {
        std::cout << Tty(Tty::RED) << e.what() << Tty(Tty::RESET) << std::endl;
        cleanSearch();
    }
}

void Interpreter::initGraphSearch(char *property, std::vector<char *> *args, int maxDepth) {
    try {
        graphSearch = new StateSpaceGraph(currentProg, ddSim, property, args, maxDepth);
    } catch (const std::exception &e) {
        std::cout << Tty(Tty::RED) << e.what() << Tty(Tty::RESET) << std::endl;
        cleanSearch();
    }
}

void Interpreter::execute() {
    if (ddSim == nullptr || graphSearch == nullptr) {
        std::cout << Tty(Tty::RED) << "Error: no simulation available" << Tty(Tty::RESET) << std::endl;
        return;
    }
    graphSearch->printCommand();
    try {
        graphSearch->search();
    } catch (const ClassicalError &e) {
        e.report();
    }
}

void Interpreter::executePCheck() {
    auto checker = std::move(runner);
    auto *stateSpaceGraph = dynamic_cast<StateSpaceGraph *>(graphSearch);
    if (!ddSim || !stateSpaceGraph || !checker) {
        std::cout << Tty(Tty::RED) << "Error: no simulation available" << Tty(Tty::RESET) << std::endl;
        return;
    }
    if (!checker->isAvailable()) {
        return;
    }
    Timer timer(true);
    stateSpaceGraph->printCommand();
    try {
        stateSpaceGraph->search();
        DTMC dtmc(currentProg, stateSpaceGraph, checker->getSaveModel());
        if (dtmc.buildModel()) {
            checker->modelCheck(dtmc.modelPath(), stateSpaceGraph->getProperty());
        }
        if (Configuration::showTiming) timer.total();
    } catch (const ClassicalError &e) {
        e.report();
    } catch (const std::ios_base::failure &e) {
        std::cerr << Tty(Tty::RED) << "Error: pcheck: cannot write model: " << e.what() << Tty(Tty::RESET) << std::endl;
    } catch (const std::exception &e) {
        std::cerr << Tty(Tty::RED) << "Error: pcheck: " << e.what() << Tty(Tty::RESET) << std::endl;
    }
    timer.stop();
}

void Interpreter::initializeSearch(int progName, ExpNode *propExp, Search::Type type, int numSols, int maxDepth, bool probMode) {
    assert(currentProg != nullptr && progName == currentProg->getName());
    cleanSearch();
    initDDSimulation();
    if (ddSim == nullptr) {
        return;
    }
    initGraphSearch(propExp, type, numSols, maxDepth, probMode);
}

void Interpreter::cleanSearch() {
    if (graphSearch != nullptr) {
        delete graphSearch;
        graphSearch = nullptr;
    }
    if (ddSim != nullptr) {
        delete ddSim;
        ddSim = nullptr;
    }
}

void Interpreter::initializePCheck(int progName, char *property, std::vector<char *> *args, int maxDepth) {
    assert(currentProg != nullptr && progName == currentProg->getName());
    cleanSearch();
    initDDSimulation();
    if (ddSim == nullptr) {
        return;
    }
    initGraphSearch(property, args, maxDepth);
    initRunner(args);
}

void Interpreter::initializeRun(int progName) {
    assert(currentProg != nullptr && progName == currentProg->getName());
    cleanSearch();
    initDDSimulation();
    if (ddSim == nullptr) {
        return;
    }
    if (!runRngSeeded) {
        if (Configuration::seedSet) {
            runRng.seed(Configuration::seed);
        } else {
            // run the simulation without a seed
            std::array<std::mt19937_64::result_type, std::mt19937_64::state_size> randomData{};
            std::random_device rd;
            std::generate(randomData.begin(), randomData.end(), [&rd]() { return rd(); });
            std::seed_seq seeds(randomData.begin(), randomData.end());
            runRng.seed(seeds);
        }
        runRngSeeded = true;
    }
    graphSearch = new ProgramRun(currentProg, ddSim, runRng);
}

void Interpreter::reseedRuns() {
    runRngSeeded = false;
}

void Interpreter::initRunner(std::vector<char *> *args) {
    runner = RunnerFactory::createRunner(args);
}

void Interpreter::finalizeProg() {
    assert(currentProg != nullptr);
    if (currentProg->getStmSeq() == nullptr) {
        // no begin section: an empty statement list
        currentProg->addStmSeq(new StmSeq());
    }
    auto oldProg = savedProgs.find(currentProg->getName());
    if (oldProg == savedProgs.end()) {
        savedProgs.insert({currentProg->getName(), currentProg});
        std::cout << "==========================================\n";
        std::cout << "prog " << Token::name(currentProg->getName()) << std::endl;
    } else {
        if (graphSearch != nullptr && graphSearch->getProg() == oldProg->second) {
            // the state graph points into the program being deleted
            cleanSearch();
        }
        delete oldProg->second;
        oldProg->second = currentProg;
        std::cout << "==========================================\n";
        std::cout << "prog " << Token::name(currentProg->getName()) << '\n';
        std::cout << Tty(Tty::GREEN) << "Advisory: " << Tty(Tty::RESET) << "redefining program " << Tty(Tty::MAGENTA) << Token::name(currentProg->getName()) << Tty(Tty::RESET) << "." << std::endl;
    }
}

void Interpreter::showPath(int stateId) {
    if (graphSearch != nullptr) {
        graphSearch->showPath(stateId);
    } else {
        std::cout << Tty(Tty::RED) << "Warning: " << Tty(Tty::RESET) << "no state graph." << std::endl;
    }
}

void Interpreter::showState(int stateId) {
    if (graphSearch != nullptr) {
        graphSearch->showState(stateId);
    } else {
        std::cout << Tty(Tty::RED) << "Warning: " << Tty(Tty::RESET) << "no state graph." << std::endl;
    }
}

void Interpreter::showQubitOrder() const {
    if (ddSim != nullptr) {
        ddSim->printQubitOrder();
    } else {
        std::cout << Tty(Tty::RED) << "Warning: " << Tty(Tty::RESET) << "no simulation available." << std::endl;
    }
}

void Interpreter::showBasisInfo(int stateId, std::string basis, bool isProb) {
    if (graphSearch != nullptr) {
        graphSearch->showBasisInfo(stateId, basis, isProb);
    } else {
        std::cout << Tty(Tty::RED) << "Warning: " << Tty(Tty::RESET) << "no state graph." << std::endl;
    }
}
