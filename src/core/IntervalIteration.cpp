//
// Created by CanhDo on 2026/12/21.
//

#include "core/IntervalIteration.hpp"
#include "core/QualitativeReachability.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace reachability {
    namespace {
        using States = std::vector<SearchGraph::State *>;

        // Each instruction is deterministic or measures one qubit. A solution
        // cutoff may leave the second outcome outside the explored graph.
        bool validRow(const SearchGraph::State &state, const SearchGraph::SkippedBranch &skipped) {
            const bool partial = state.stateNr == skipped.source;
            const auto &edges = state.nextStates;
            if (edges.empty()) {
                return !partial;
            }
            if (edges.size() > 2 || (partial && edges.size() != 1)) {
                return false;
            }
            double sum = partial ? skipped.probability.raw() : 0.0;
            if (partial && !(sum > 0.0)) {
                return false;
            }
            for (const auto &edge: edges) {
                const double weight = edge.second.raw();
                if (!(weight > 0.0)) {
                    return false;
                }
                sum += weight;
            }
            return std::abs(sum - 1.0) <= 1e-9;
        }

        double down(double value) {
            return std::nextafter(value, 0.0);
        }

        double up(double value) {
            return std::nextafter(value, std::numeric_limits<double>::infinity());
        }

        Interval update(const SearchGraph::State &state, const std::vector<Interval> &bounds,
                        const SearchGraph::SkippedBranch &skipped) {
            const auto &edges = state.nextStates;
            const auto &[first, weight] = edges.front();
            const Interval a = bounds[first];
            const bool partial = state.stateNr == skipped.source;
            // case 1: deterministic transition or two outcomes lead to the same successor state
            if (!partial && (edges.size() == 1 || edges[1].first == first)) {
                return a;
            }
            // case 2: self-loop elimination x(s) = p . x(s) + (1 - p) . x(t) => x(s) = x(t)
            if (!partial && edges[1].first == state.stateNr) {
                return a;
            }
            const Interval b = partial ? Interval{0.0, 0.0} : bounds[edges[1].first];
            if (first == state.stateNr) {
                return b;
            }
            // case 3: two measurement outcomes lead to different successor states
            const double p = weight.raw();
            const double q = partial ? skipped.probability.raw() : edges[1].second.raw();
            // Enclose (p*a + q*b)/(p+q) for the stored binary weights.
            // Round the denominator in the opposite direction from the numerator.
            const double lower = down(std::fma(p, a.lower, down(q * b.lower)));
            const double upper = up(std::fma(p, a.upper, up(q * b.upper)));
            return {down(lower / up(p + q)), up(upper / down(p + q))};
        }
    }

    Result intervalIteration(const States &states, const std::unordered_set<int> &targets,
                             SearchGraph::SkippedBranch skipped, int maxSweeps, double tolerance) {
        if (states.empty()) {
            return {{0, 1}, 0, Status::InvalidModel};
        }
        for (const auto *state: states) {
            if (targets.count(state->stateNr)) {
                continue;
            }
            if (!validRow(*state, skipped)) {
                return {{0, 1}, 0, Status::InvalidModel};
            }
        }
        const auto [classes, unknowns] = qualitativePreprocessing(states, targets, skipped);
        if (classes.front() != StateClass::Unknown) {
            const double value = classes.front() == StateClass::One ? 1.0 : 0.0;
            return {{value, value}, 0, Status::Converged};
        }
        std::vector<Interval> bounds;
        bounds.reserve(states.size());
        for (const auto kind: classes) {
            bounds.push_back({kind == StateClass::One ? 1.0 : 0.0, kind == StateClass::Zero ? 0.0 : 1.0});
        }
        const auto &initial = bounds.front();
        for (int sweep = 0; sweep < maxSweeps; ++sweep) {
            bool changed = false;
            // Gauss-Seidel in reverse discovery order propagates both bounds
            // through straight-line code in a single sweep.
            for (auto it = unknowns.rbegin(); it != unknowns.rend(); ++it) {
                auto &value = bounds[*it];
                const auto next = update(*states[*it], bounds, skipped);
                const Interval tighter{std::max(value.lower, next.lower), std::min(value.upper, next.upper)};
                changed |= tighter.lower != value.lower || tighter.upper != value.upper;
                value = tighter;
            }
            if (up(initial.upper - initial.lower) <= tolerance) {
                return {initial, sweep + 1, Status::Converged};
            }
            if (!changed) {
                return {initial, sweep + 1, Status::Stagnated};
            }
        }
        return {initial, maxSweeps, Status::IterationLimit};
    }
}
