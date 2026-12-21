//
// Created by CanhDo on 2026/12/15.
//

#include "ast/MeasAssignStmNode.hpp"
#include "utility/HashUtil.hpp"
#include <functional>
#include <iostream>

MeasAssignStmNode::MeasAssignStmNode(CVarExpNode *target, MeasExpNode *meas) : target{target}, meas{meas} {
}

std::size_t MeasAssignStmNode::getHash() const {
    return HashUtil::combinedHash(std::hash<CVarExpNode *>{}(target), std::hash<MeasExpNode *>{}(meas));
}

bool MeasAssignStmNode::isEqual(const Node &other) const {
    const auto *otherAssign = dynamic_cast<const MeasAssignStmNode *>(&other);
    return otherAssign != nullptr && target == otherAssign->target && meas == otherAssign->meas;
}

bool MeasAssignStmNode::isShared() const {
    return true;
}

bool MeasAssignStmNode::hasTarget() const {
    return target != nullptr;
}

CVarExpNode *MeasAssignStmNode::getTarget() const {
    return target;
}

MeasExpNode *MeasAssignStmNode::getMeas() const {
    return meas;
}

void MeasAssignStmNode::dump(bool recursive) {
    info();
    std::cout << std::endl;
}

void MeasAssignStmNode::info() {
    if (hasTarget()) {
        target->info();
        std::cout << " := ";
    }
    meas->info();
    std::cout << ";";
}
