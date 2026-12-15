//
// Created by CanhDo on 2026/12/15.
//

#ifndef CSTATE_HPP
#define CSTATE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

// Handle for a classical state: the values of all classical (bit and int) variables of a program, one
// 64-bit slot per scalar and per array element, in the slot order of the symbol table.
struct CState {
    const std::vector<std::int64_t> *store{nullptr};

    CState() = default;
    explicit CState(const std::vector<std::int64_t> *store) : store{store} {}

    // identity of the interned store, used for state hashing/deduplication
    [[nodiscard]] const void *node() const {
        return store;
    }

    [[nodiscard]] std::int64_t get(std::size_t slot) const {
        return store->at(slot);
    }

    [[nodiscard]] std::size_t size() const {
        return store->size();
    }

    [[nodiscard]] const std::vector<std::int64_t> &values() const {
        return *store;
    }
};

#endif//CSTATE_HPP
