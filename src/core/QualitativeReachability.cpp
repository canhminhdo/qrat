#include "core/QualitativeReachability.hpp"
#include <queue>

namespace reachability {
    namespace {
        using States = std::vector<SearchGraph::State *>;

        template<class Visit>
        void visitPredecessors(const States &states, std::queue<int> &pending, Visit visit) {
            while (!pending.empty()) {
                const auto *state = states.at(pending.front());
                pending.pop();
                if (state->parent != -1 && visit(state->parent)) {
                    pending.push(state->parent);
                }
                for (const int parent: state->otherParents) {
                    if (visit(parent)) {
                        pending.push(parent);
                    }
                }
            }
        }
    }

    QualitativeResult qualitativePreprocessing(const States &states, const std::unordered_set<int> &targets,
                                               const SearchGraph::SkippedBranch &skipped) {
        QualitativeResult result;
        auto &classes = result.classification;
        classes.resize(states.size(), StateClass::Zero);
        std::queue<int> pending;

        // Only states with a path to a target are candidates for probability one.
        for (const int id: targets) {
            classes.at(id) = StateClass::One;
            pending.push(id);
        }
        visitPredecessors(states, pending, [&](int id) {
            if (classes[id] != StateClass::Zero) {
                return false;
            }
            classes[id] = StateClass::One;
            return true;
        });

        // A skipped outcome leads outside the explored graph and contributes
        // zero, even if every recorded successor reaches a target almost surely.
        for (const auto *state: states) {
            const int id = state->stateNr;
            if (classes[id] == StateClass::Zero) {
                pending.push(id);
            } else if (id == skipped.source && !targets.count(id)) {
                classes[id] = StateClass::Unknown;
                pending.push(id);
            }
        }
        // In a finite chain, reaching a target is almost sure exactly when
        // failure cannot be reached first. Stop at targets in this reverse pass.
        visitPredecessors(states, pending, [&](int id) {
            if (classes[id] != StateClass::One || targets.count(id)) {
                return false;
            }
            classes[id] = StateClass::Unknown;
            return true;
        });
        for (const auto *state: states) {
            if (classes[state->stateNr] == StateClass::Unknown) {
                result.unknowns.push_back(state->stateNr);
            }
        }
        return result;
    }
}
