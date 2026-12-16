//
// Created by CanhDo on 2026/12/15.
//

#include "core/CStateTable.hpp"
#include "utility/HashUtil.hpp"
#include <functional>

std::size_t CStateTable::StoreHash::operator()(const std::vector<int> &values) const {
    std::size_t hash = std::hash<std::size_t>{}(values.size());
    for (const auto value: values) {
        hash = HashUtil::combinedHash(hash, std::hash<int>{}(value));
    }
    return hash;
}

CState CStateTable::intern(const std::vector<int> &values) {
    const auto [it, inserted] = stores.insert(values);
    return CState(&*it);
}

CState CStateTable::set(CState base, std::size_t slot, int value) {
    if (base.get(slot) == value) {
        return base;
    }
    std::vector<int> values = base.values();
    values[slot] = value;
    return intern(values);
}

std::size_t CStateTable::size() const {
    return stores.size();
}
