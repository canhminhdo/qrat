//
// Created by CanhDo on 2026/12/15.
//

#include "core/CStateTable.hpp"
#include "utility/HashUtil.hpp"
#include <functional>

std::size_t CStateTable::StoreHash::operator()(const std::vector<std::int64_t> &values) const {
    std::size_t hash = std::hash<std::size_t>{}(values.size());
    for (const auto value: values) {
        hash = HashUtil::combinedHash(hash, std::hash<std::int64_t>{}(value));
    }
    return hash;
}

CState CStateTable::intern(const std::vector<std::int64_t> &values) {
    const auto [it, inserted] = stores.insert(values);
    return CState(&*it);
}

CState CStateTable::set(CState base, std::size_t slot, std::int64_t value) {
    if (base.get(slot) == value) {
        return base;
    }
    std::vector<std::int64_t> values = base.values();
    values[slot] = value;
    return intern(values);
}

std::size_t CStateTable::size() const {
    return stores.size();
}
