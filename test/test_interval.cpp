//
// Created by CanhDo on 2026/12/21.
//

#include "core/IntervalIteration.hpp"
#include "core/QualitativeReachability.hpp"
#include "gtest/gtest.h"
#include <limits>

namespace {
    using reachability::intervalIteration;
    using reachability::StateClass;
    using reachability::Status;

    struct Graph {
        std::vector<SearchGraph::State> data;
        std::vector<SearchGraph::State *> states;

        explicit Graph(int count) {
            data.reserve(count);
            for (int i = 0; i < count; ++i) {
                auto &state = data.emplace_back(0, CState{}, QState{});
                state.stateNr = i;
                states.push_back(&state);
            }
        }

        void edge(int from, int to, double weight = 1) {
            data[from].nextStates.emplace_back(to, weight);
            auto &dest = data[to];
            if (dest.parent == -1 && to != 0) {
                dest.parent = from;
            } else {
                dest.otherParents.push_back(from);
            }
        }
    };
}

TEST(QualitativeReachability, removesAlmostSureLoopFromMixedGraph) {
    Graph graph(6);
    graph.edge(0, 1);
    graph.edge(1, 2, 0.5);
    graph.edge(1, 3, 0.5);
    graph.edge(2, 2, 0.5);
    graph.edge(2, 4, 0.5);
    graph.edge(3, 3);
    graph.edge(4, 5); // Failure after the target is irrelevant.
    const auto result = reachability::qualitativePreprocessing(graph.states, {4});
    EXPECT_EQ(result.classification, (std::vector<StateClass>{StateClass::Unknown, StateClass::Unknown,
                                                            StateClass::One, StateClass::Zero,
                                                            StateClass::One, StateClass::Zero}));
    EXPECT_EQ(result.unknowns, (std::vector<int>{0, 1}));
}

TEST(QualitativeReachability, skippedOutcomePropagatesToPredecessors) {
    Graph graph(3);
    graph.edge(0, 1);
    graph.edge(1, 2, 0.5);
    const auto result = reachability::qualitativePreprocessing(graph.states, {2}, {1, 0.5});
    EXPECT_EQ(result.unknowns, (std::vector<int>{0, 1}));
    EXPECT_EQ(result.classification[2], StateClass::One);
}

TEST(IntervalIteration, zeroAndOneBeforeIteration) {
    Graph graph(4);
    graph.edge(0, 1);
    graph.edge(1, 0, 1);
    graph.edge(1, 2, 1e-20); // 1 - p would round to zero
    graph.edge(2, 3);        // a failure after the target cannot affect reachability
    graph.edge(3, 3);
    const auto certain = intervalIteration(graph.states, {2});
    EXPECT_EQ(certain.status, Status::Converged);
    EXPECT_EQ(certain.sweeps, 0);
    EXPECT_EQ(certain.bounds.lower, 1);
    EXPECT_EQ(certain.bounds.upper, 1);
    const auto impossible = intervalIteration(graph.states, {});
    EXPECT_EQ(impossible.sweeps, 0);
    EXPECT_EQ(impossible.bounds.upper, 0);
}

TEST(IntervalIteration, reverseGaussSeidelEliminatesSelfLoopInOneSweep) {
    Graph graph(5);
    graph.edge(0, 1);
    graph.edge(1, 1, 1);
    graph.edge(1, 2, 1e-20);
    graph.edge(2, 3, 0.25);
    graph.edge(2, 4, 0.75);
    graph.edge(4, 4);
    const auto result = intervalIteration(graph.states, {3}, {}, 1);
    EXPECT_EQ(result.status, Status::Converged);
    EXPECT_EQ(result.sweeps, 1);
    EXPECT_LE(result.bounds.lower, 0.25);
    EXPECT_GE(result.bounds.upper, 0.25);
    EXPECT_LE(result.bounds.upper - result.bounds.lower, 1e-9);
}

TEST(IntervalIteration, cycleWithTwoExitsEnclosesOneThird) {
    Graph graph(4);
    graph.edge(0, 1, 0.5);
    graph.edge(0, 2, 0.5);
    graph.edge(1, 0, 0.5);
    graph.edge(1, 3, 0.5);
    graph.edge(2, 2);
    // x = (x + 1) / 4
    const auto result = intervalIteration(graph.states, {3});
    EXPECT_EQ(result.status, Status::Converged);
    EXPECT_GT(result.sweeps, 1);
    EXPECT_LE(result.bounds.lower, 1.0 / 3);
    EXPECT_GE(result.bounds.upper, 1.0 / 3);
    EXPECT_LE(result.bounds.upper - result.bounds.lower, 1e-9);
}

TEST(IntervalIteration, tinyChangesDoNotImplyConvergence) {
    Graph graph(5);
    graph.edge(0, 1);
    graph.edge(1, 0, 1 - 1e-12);
    graph.edge(1, 2, 1e-12);
    graph.edge(2, 3, 0.5);
    graph.edge(2, 4, 0.5);
    const auto result = intervalIteration(graph.states, {3}, {}, 10);
    EXPECT_EQ(result.status, Status::IterationLimit);
    EXPECT_EQ(result.sweeps, 10);
    EXPECT_LT(result.bounds.lower, 1e-9);
    EXPECT_GT(result.bounds.upper, 1 - 1e-9);
}

TEST(IntervalIteration, incompleteRowNeedsSkippedWeight) {
    Graph graph(2);
    graph.edge(0, 1, 0.75);
    EXPECT_EQ(intervalIteration(graph.states, {1}).status, Status::InvalidModel);
    const auto result = intervalIteration(graph.states, {1}, {0, 0.25});
    EXPECT_EQ(result.status, Status::Converged);
    EXPECT_LE(result.bounds.lower, 0.75);
    EXPECT_GE(result.bounds.upper, 0.75);
    EXPECT_LT(result.bounds.upper, 0.76);
}

TEST(IntervalIteration, skippedWeightSurvivesRoundingNearOne) {
    Graph graph(2);
    graph.edge(0, 1, 1);
    const auto tiny = intervalIteration(graph.states, {1}, {0, 1e-20});
    EXPECT_EQ(tiny.status, Status::Converged);
    EXPECT_LT(tiny.bounds.lower, 1);
    EXPECT_EQ(tiny.bounds.upper, 1);

    const auto result = intervalIteration(graph.states, {1}, {0, 1e-12});
    const double expected = 1 / (1 + 1e-12);
    EXPECT_LE(result.bounds.lower, expected);
    EXPECT_GE(result.bounds.upper, expected);
    EXPECT_LT(result.bounds.upper, 1);
}

TEST(IntervalIteration, detectsStagnationAndInvalidWeights) {
    Graph graph(3);
    graph.edge(0, 1, 0.5);
    graph.edge(0, 2, 0.5);
    const auto result = intervalIteration(graph.states, {1}, {}, 100, 1e-20);
    EXPECT_EQ(result.status, Status::Stagnated);
    EXPECT_LE(result.bounds.lower, 0.5);
    EXPECT_GE(result.bounds.upper, 0.5);
    graph.data[0].nextStates.back().second = std::numeric_limits<double>::quiet_NaN();
    EXPECT_EQ(intervalIteration(graph.states, {1}).status, Status::InvalidModel);
}
