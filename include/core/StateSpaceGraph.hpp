//
// Created by CanhDo on 2025/06/08.
//

#ifndef STATESPACEGRAPH_HPP
#define STATESPACEGRAPH_HPP

#include "SearchGraph.hpp"

class StateSpaceGraph : public SearchGraph {
public:
    StateSpaceGraph(SyntaxProg *currentProg, SimulationBase *ddSim, char *property, std::vector<char *> *args,
                    int maxDepth);
    ~StateSpaceGraph() override;

    void search() override;
    bool checkSearchCondition() override;
    void checkState(State *s, const Timer &timer) override;
    void printExploredStates(const Timer &timer) const override;
    void printCommand() override;
    void dump() const override;
    std::unordered_map<int, std::vector<int>> &getProp2States();
    std::vector<int> &getEndingStates();
    std::string getProperty() const;
    bool hasDepthBound() const;
    const std::vector<int> &getCutStates() const;

private:
    char *property;
    std::unordered_map<int, std::vector<int>> prop2States;
    std::vector<int> ending;
    std::vector<char *> *args;
    int depthBound;
    std::vector<int> cutStates;
};

#endif//STATESPACEGRAPH_HPP
