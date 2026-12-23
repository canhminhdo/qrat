//
// Created by CanhDo on 2024/11/15.
//

#ifndef INTERPRETER_HPP
#define INTERPRETER_HPP

#include "model/Runner.hpp"
#include "StateTransitionGraph.hpp"
#include "core/SyntaxProg.hpp"
#include "core/Token.hpp"
#include "dd/SimulationBase.hpp"
#include "core/SearchGraph.hpp"
#include <memory>
#include <random>

class Interpreter {
public:
    Interpreter() = default;

    void setCurrentProg(Token progName);

    SyntaxProg *getCurrentProg() const;

    void discardCurrentProg();

    const SyntaxProg *getSearchedProg() const;

    bool existProg(Token progName);

    void initDDSimulation();

    void initGraphSearch(ExpNode *propExp, Search::Type type, int numSols, int maxDepth, bool probMode = false);

    void initGraphSearch(char *property, std::vector<char *> *args, int maxDepth);

    void execute();

    void executePCheck();

    void initializeSearch(int progName, ExpNode *propExp, Search::Type type, int numSols, int maxDepth,
                          bool probMode = false);

    void initializePCheck(int progName, char *property, std::vector<char *> *args, int maxDepth);

    void initRunner(std::vector<char *> *args);

    // prepares a run of the program
    void initializeRun(int progName);

    // the next run seeds its generator again
    void reseedRuns();

    void cleanSearch();

    void finalizeProg();

    void showPath(int stateId);

    void showState(int stateId);

    void showQubitOrder() const;

    void showBasisInfo(int stateId, std::string basis, bool isProb = true);

private:
    SyntaxProg *currentProg{nullptr};
    SimulationBase *ddSim{nullptr};
    SearchGraph *graphSearch{nullptr};
    std::unique_ptr<Runner> runner;
    std::unordered_map<int, SyntaxProg *> savedProgs;

    // draws the measurement outcomes of the run command, shared by all runs of the session
    std::mt19937_64 runRng;
    bool runRngSeeded{false};
};
#endif//INTERPRETER_HPP
