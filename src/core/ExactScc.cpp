#include "core/ExactScc.hpp"
#include "core/QualitativeReachability.hpp"
#include <algorithm>
#include <cassert>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

namespace reachability {
    namespace {
        using Dw = dd::exact::Dw;
        using States = std::vector<SearchGraph::State *>;
        using DenseMatrix = std::vector<std::vector<Dw>>;
        using SparseMatrix = std::vector<std::map<std::size_t, Dw>>;
        // Cap dense storage at 64 * 65 exact numbers per component.
        constexpr std::size_t denseLimit = 64;

        // Solve one augmented system in place, leaving the solution in the last column.
        void eliminate(DenseMatrix &a) {
            const auto n = a.size();
            for (std::size_t k = 0; k < n; ++k) {
                auto pivot = k;
                while (pivot < n && a[pivot][k].isZero()) {
                    ++pivot;
                }
                if (pivot == n) {
                    throw std::runtime_error("Exact SCC elimination: singular component");
                }
                std::swap(a[k], a[pivot]);
                if (!a[k][k].isOne()) {
                    const auto inverse = a[k][k].inverse();
                    for (auto j = k; j <= n; ++j) {
                        if (!a[k][j].isZero()) {
                            a[k][j] *= inverse;
                        }
                    }
                }
                for (auto i = k + 1; i < n; ++i) {
                    if (a[i][k].isZero()) {
                        continue;
                    }
                    for (auto j = k + 1; j <= n; ++j) {
                        if (!a[k][j].isZero()) {
                            a[i][j] -= a[i][k] * a[k][j];
                        }
                    }
                    a[i][k] = Dw::zero();
                }
            }
            for (auto i = n; i-- > 0;) {
                for (auto j = i + 1; j < n; ++j) {
                    if (!a[i][j].isZero()) {
                        a[i][n] -= a[i][j] * a[j][n];
                    }
                }
            }
        }

        // Only visit rows with a nonzero entry below the pivot. Update the
        // column index when elimination creates or removes a coefficient.
        void eliminate(SparseMatrix &a) {
            const auto n = a.size();
            std::vector<std::set<std::size_t>> below(n);
            for (std::size_t i = 0; i < n; ++i) {
                for (const auto &[j, value]: a[i]) {
                    if (j < i && !value.isZero()) {
                        below[j].insert(i);
                    }
                }
            }
            // After qualitative preprocessing every SCC is transient. Every
            // principal submatrix of I - P_internal is nonsingular, so exact
            // elimination in this order needs no row swaps.
            for (std::size_t k = 0; k < n; ++k) {
                const auto pivot = a[k].extract(k);
                if (pivot.empty() || pivot.mapped().isZero()) {
                    throw std::runtime_error("Exact SCC elimination: singular component");
                }
                if (!pivot.mapped().isOne()) {
                    const auto inverse = pivot.mapped().inverse();
                    for (auto &entry: a[k]) {
                        entry.second *= inverse;
                    }
                }
                for (const auto i: below[k]) {
                    const auto factor = a[i].extract(k);
                    for (const auto &[j, value]: a[k]) {
                        auto [it, inserted] = a[i].try_emplace(j);
                        it->second -= factor.mapped() * value;
                        if (it->second.isZero()) {
                            a[i].erase(it);
                            if (j < i) {
                                below[j].erase(i);
                            }
                        } else if (inserted && j < i) {
                            below[j].insert(i);
                        }
                    }
                }
                below[k].clear();
            }
            for (auto i = n; i-- > 0;) {
                auto &rhs = a[i][n];
                for (const auto &[j, value]: a[i]) {
                    if (j < n) {
                        rhs -= value * a[j].at(n);
                    }
                }
            }
        }

        struct Node {
            int index = -1;  // DFS discovery order, also the index into values
            int low = -1;
            bool active = false;
            int column = -1; // local to the component being solved
        };

        class Solver {
        public:
            Solver(const States &states, const QualitativeResult &result)
                : states(states), classes(result.classification), nodes(states.size()), values(result.unknowns.size()) {}

            Dw solve() {
                // Iterative Tarjan traversal. A DFS frame can finish while its vertex
                // remains on the active stack until the root of its SCC finishes.
                struct Frame {
                    int id;
                    std::size_t next;
                };
                std::vector<Frame> dfs;
                std::vector<int> active;
                std::vector<int> component;
                int index = 0;
                auto discover = [&](int id) {
                    auto &node = nodes[id];
                    node.index = node.low = index++;
                    node.active = true;
                    active.push_back(id);
                    dfs.push_back({id, 0});
                };

                // Only unknown states reachable from the initial state without
                // crossing a known boundary can affect the answer.
                discover(0);
                while (!dfs.empty()) {
                    const int id = dfs.back().id;
                    auto &node = nodes[id];
                    const auto &edges = states[id]->nextStates;
                    if (dfs.back().next < edges.size()) {
                        const int to = edges[dfs.back().next++].first;
                        if (classes[to] == StateClass::Unknown) {
                            if (nodes[to].index == -1) {
                                discover(to);
                            } else if (nodes[to].active) {
                                node.low = std::min(node.low, nodes[to].index);
                            }
                        }
                        continue;
                    }

                    dfs.pop_back();
                    if (!dfs.empty()) {
                        auto &parent = nodes[dfs.back().id];
                        parent.low = std::min(parent.low, node.low);
                    }
                    if (node.low == node.index) {
                        component.clear();
                        do {
                            const int member = active.back();
                            active.pop_back();
                            nodes[member].active = false;
                            component.push_back(member);
                        } while (component.back() != id);
                        // Tarjan emits sinks first. All external successors are known.
                        const auto n = component.size();
                        if (n == 1) {
                            solveSingleton(id);
                        } else if (n <= denseLimit) {
                            solveComponent(component, DenseMatrix(n, std::vector<Dw>(n + 1)));
                        } else {
                            solveComponent(component, SparseMatrix(n));
                        }
                    }
                }
                return values.front();
            }

        private:
            const States &states;
            const std::vector<StateClass> &classes;
            std::vector<Node> nodes;
            std::vector<Dw> values;

            Dw contribution(int to, const Prob &weight) const {
                if (classes[to] == StateClass::Zero) {
                    return Dw::zero();
                }
                if (classes[to] == StateClass::One) {
                    return weight.exactValue();
                }
                const auto &node = nodes[to];
                assert(node.index >= 0 && !node.active && node.column == -1);
                const auto &value = values[node.index];
                const auto p = weight.exactValue();
                return p.isOne() ? value : p * value;
            }

            void solveSingleton(int id) {
                auto denominator = Dw::one();
                auto &value = values[nodes[id].index];
                for (const auto &[to, weight]: states[id]->nextStates) {
                    if (to == id) {
                        denominator -= weight.exactValue();
                    } else {
                        value += contribution(to, weight);
                    }
                }
                if (denominator.isZero()) {
                    throw std::runtime_error("Exact SCC elimination: closed singleton");
                }
                if (!denominator.isOne()) {
                    value *= denominator.inverse();
                }
            }

            template<class Matrix>
            void solveComponent(const std::vector<int> &component, Matrix matrix) {
                const auto n = component.size();
                for (std::size_t i = 0; i < n; ++i) {
                    nodes[component[i]].column = static_cast<int>(i);
                }
                // (I - P_internal) x = P_external x_solved. Multiple outcomes
                // leading to the same state must contribute to the same entry.
                for (std::size_t i = 0; i < n; ++i) {
                    matrix[i][i] = Dw::one();
                    for (const auto &[to, weight]: states[component[i]]->nextStates) {
                        const int column = nodes[to].column;
                        if (column >= 0) {
                            matrix[i][column] -= weight.exactValue();
                        } else if (classes[to] != StateClass::Zero) {
                            matrix[i][n] += contribution(to, weight);
                        }
                    }
                }
                eliminate(matrix);
                for (std::size_t i = 0; i < n; ++i) {
                    auto &node = nodes[component[i]];
                    values[node.index] = std::move(matrix[i][n]);
                    node.column = -1;
                }
            }
        };
    }

    dd::exact::Dw exactScc(const std::vector<SearchGraph::State *> &states,
                           const std::unordered_set<int> &targets, const SearchGraph::SkippedBranch &skipped) {
        const auto result = qualitativePreprocessing(states, targets, skipped);
        if (result.classification.front() == StateClass::Zero) {
            return Dw::zero();
        }
        if (result.classification.front() == StateClass::One) {
            return Dw::one();
        }
        return Solver(states, result).solve();
    }
}
