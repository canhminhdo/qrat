//
// Created by CanhDo on 2026/12/20.
//

#ifndef ENDLESSLOOPCHECK_HPP
#define ENDLESSLOOPCHECK_HPP

#include "core/ControlFlowGraph.hpp"
#include <climits>
#include <cstdint>
#include <vector>

// Brent's cycle detection on the visits to loop heads inside one atomic step.
class EndlessLoopCheck {
public:
    // Called at each classical branch `pc` of `cfg` that the atomic step reaches, before its condition is tested with `values`
    void visit(const ControlFlowGraph &cfg, int pc, const std::vector<int> &values);

private:
    // records a visit to the loop head at location `head`, and returns the outermost loop head on the cycle found, or -1
    int findCycle(int head, const std::vector<int> &values);

    int savedHead{-1};
    std::vector<int> savedValues;
    int minHead{INT_MAX};
    std::uint64_t power{1};
    std::uint64_t count{0};
};

#endif//ENDLESSLOOPCHECK_HPP
