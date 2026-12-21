//
// Created by CanhDo on 2024/11/19.
//

#include "core/VarSymbol.hpp"
#include "core/Token.hpp"
#include <cassert>
#include <iostream>

VarSymbol::VarSymbol(int name, Type type, int arraySize, int slot)
    : name(name), type(type), arraySize(arraySize), slot(slot) {
    if (isCVar()) {
        initValues.assign(getNumSlots(), 0);
    } else {
        qInitValues.assign(getNumSlots(), nullptr);
    }
}

int VarSymbol::getName() const {
    return name;
}

Type VarSymbol::getType() const {
    return type;
}

bool VarSymbol::isQVar() const {
    return type == Type::Qubit;
}

bool VarSymbol::isCVar() const {
    return isClassicalType(type);
}

int VarSymbol::getArraySize() const {
    return arraySize;
}

bool VarSymbol::isArray() const {
    return arraySize > 0;
}

int VarSymbol::getNumSlots() const {
    return isArray() ? arraySize : 1;
}

int VarSymbol::getSlot() const {
    return slot;
}

const std::vector<int> &VarSymbol::getInitValues() const {
    return initValues;
}

void VarSymbol::setInitValue(int element, int value) {
    assert(element >= 0 && element < static_cast<int>(initValues.size()));
    initValues[element] = value;
}

void VarSymbol::setInitValues(const std::vector<int> &values) {
    assert(values.size() == initValues.size());
    initValues = values;
}

Node *VarSymbol::getQInitValue(int element) const {
    assert(element >= 0 && element < static_cast<int>(qInitValues.size()));
    return qInitValues[element];
}

void VarSymbol::setQInitValue(int element, Node *value) {
    assert(element >= 0 && element < static_cast<int>(qInitValues.size()));
    qInitValues[element] = value;
}

void VarSymbol::dump() const {
    std::cout << "\tVariable: " << Token::name(name) << ", type: " << getTypeName(type);
    if (isArray()) {
        std::cout << "[" << arraySize << "]";
    }
    std::cout << std::endl;
    for (auto *value: qInitValues) {
        if (value != nullptr) {
            value->dump();
        }
    }
}
