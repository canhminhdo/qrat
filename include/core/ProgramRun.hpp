//
// Created by CanhDo on 2026/12/18.
//

#ifndef PROGRAMRUN_HPP
#define PROGRAMRUN_HPP

#include "core/SearchGraph.hpp"
#include <random>
#include <vector>

// One random execution of a program
class ProgramRun : public SearchGraph {
public:
    ProgramRun(SyntaxProg *currentProg, SimulationBase *ddSim, std::mt19937_64 &rng);

    void search() override;

    bool checkSearchCondition() override;

    void checkState(State *s, const Timer &timer) override;

    void printExploredStates(const Timer &timer) const override;

    void printCommand() override;

    void dump() const override;

private:
    int step(int pc, std::vector<int> &values, QState &v);

    int stepAtomic(int pc, std::vector<int> &values, QState &v);

    int drawOutcome(const Prob &pZero, const Prob &pOne);

    void moveTo(QState &v, const QState &next);

    void keepState(int pc, const std::vector<int> &values, const QState &v);

    std::mt19937_64 &rng;
};

#endif//PROGRAMRUN_HPP
