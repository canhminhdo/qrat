//
// Created by CanhDo on 2026/12/21.
//

#ifndef INTERVALITERATION_HPP
#define INTERVALITERATION_HPP

#include "core/SearchGraph.hpp"
#include <unordered_set>
#include <vector>

namespace reachability {
    inline constexpr double defaultTolerance = 1e-9;

    struct Interval {
        double lower;
        double upper;
    };

    enum class Status { Converged, IterationLimit, Stagnated, InvalidModel };

    struct Result {
        Interval bounds;
        int sweeps;
        Status status;
    };

    Result intervalIteration(const std::vector<SearchGraph::State *> &states,
                             const std::unordered_set<int> &targets,
                             SearchGraph::SkippedBranch skipped = {}, int maxSweeps = 100000,
                             double tolerance = defaultTolerance);
}

#endif//INTERVALITERATION_HPP
