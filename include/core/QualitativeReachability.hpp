#ifndef QUALITATIVEREACHABILITY_HPP
#define QUALITATIVEREACHABILITY_HPP

#include "core/SearchGraph.hpp"
#include <unordered_set>
#include <vector>

namespace reachability {
    enum class StateClass { Zero, One, Unknown };

    struct QualitativeResult {
        std::vector<StateClass> classification;
        std::vector<int> unknowns; // State IDs in discovery order.
    };

    QualitativeResult qualitativePreprocessing(const std::vector<SearchGraph::State *> &states,
                                               const std::unordered_set<int> &targets,
                                               const SearchGraph::SkippedBranch &skipped = {});
}

#endif // QUALITATIVEREACHABILITY_HPP
