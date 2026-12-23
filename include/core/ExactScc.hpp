#ifndef EXACTSCC_HPP
#define EXACTSCC_HPP

#include "core/SearchGraph.hpp"
#include <unordered_set>
#include <vector>

namespace reachability {
    // Exact reachability from state 0 on the explored graph.
    dd::exact::Dw exactScc(const std::vector<SearchGraph::State *> &states,
                           const std::unordered_set<int> &targets,
                           const SearchGraph::SkippedBranch &skipped = {});
}

#endif // EXACTSCC_HPP
