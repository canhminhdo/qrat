//
// Created by CanhDo on 2026/12/22.
//

#ifndef STATEOUTPUT_HPP
#define STATEOUTPUT_HPP

#include <cstddef>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace stateOutput {
    // Walk nonzero branches only, keeping the basis path indexed by qubit position.
    template<class Edge, class AtLevel, class PrintAmplitude>
    void printVector(const Edge &root, std::size_t n, AtLevel atLevel, PrintAmplitude printAmplitude) {
        struct Frame {
            const Edge *edge;
            std::size_t remaining;
            char bit;
        };
        std::vector<Frame> stack{{&root, n, '0'}};
        std::string path(n, '0');
        std::size_t printed = 0;
        while (!stack.empty()) {
            const auto [edge, remaining, bit] = stack.back();
            stack.pop_back();
            if (edge->isZeroTerminal()) {
                continue;
            }
            if (remaining < n) {
                path[remaining] = bit;
            }
            if (remaining == 0) {
                // For registers too wide for the dense printers, bound output
                // even if a compact DD represents exponentially many terms.
                constexpr std::size_t previewLimit = 1024;
                if (n >= std::numeric_limits<std::size_t>::digits && printed == previewLimit) {
                    std::cout << "... state display truncated after " << printed << " terms.\n";
                    return;
                }
                std::cout << std::string(path.rbegin(), path.rend()) << ": ";
                printAmplitude(path);
                std::cout << '\n';
                ++printed;
                continue;
            }
            // A skipped vector level has the same subtree for either bit.
            // Push 1 first so the output stays in ascending basis order.
            const auto q = remaining - 1;
            const bool split = atLevel(*edge, q);
            stack.push_back({split ? &edge->p->e[1] : edge, q, '1'});
            stack.push_back({split ? &edge->p->e[0] : edge, q, '0'});
        }
    }
}

#endif//STATEOUTPUT_HPP
