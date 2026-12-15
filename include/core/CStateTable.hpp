//
// Created by CanhDo on 2026/12/15.
//

#ifndef CSTATETABLE_HPP
#define CSTATETABLE_HPP

#include "core/CState.hpp"
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>

// Owns one copy of each distinct classical store reached by a search and hands out CState handles to
// them, so that equal classical states share one store and compare by pointer.
// A store never changes once interned: an assignment makes a new store through CStateTable::set().
class CStateTable {
public:
    // the handle of the store with these values, adding the store if it is new
    CState intern(const std::vector<std::int64_t> &values);

    // the handle of the store equal to base except that the slot holds value
    CState set(CState base, std::size_t slot, std::int64_t value);

    [[nodiscard]] std::size_t size() const;

private:
    struct StoreHash {
        std::size_t operator()(const std::vector<std::int64_t> &values) const;
    };

    std::unordered_set<std::vector<std::int64_t>, StoreHash> stores;
};

#endif//CSTATETABLE_HPP
