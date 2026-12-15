//
// Created by CanhDo on 2024/11/19.
//

#include "core/VarSymbol.hpp"
#include "core/Token.hpp"
#include <cassert>
#include <iostream>

VarSymbol::VarSymbol(int name, Type type, Node *value, int arraySize, int slot)
    : name(name), type(type), value(value), arraySize(arraySize), slot(slot) {
    if (isCVar()) {
        initValues.assign(getNumSlots(), 0);
    }
}

int VarSymbol::getName() const {
    return name;
}

Type VarSymbol::getType() const {
    return type;
}

void VarSymbol::setValue(Node *value) {
    this->value = value;
}

Node *VarSymbol::getValue() {
    return value;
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

const std::vector<std::int64_t> &VarSymbol::getInitValues() const {
    return initValues;
}

void VarSymbol::setInitValue(int element, std::int64_t value) {
    assert(element >= 0 && element < static_cast<int>(initValues.size()));
    initValues[element] = value;
}

void VarSymbol::setInitValues(const std::vector<std::int64_t> &values) {
    assert(values.size() == initValues.size());
    initValues = values;
}

void VarSymbol::dump() const {
    std::cout << "\tVariable: " << Token::name(name) << ", type: " << getTypeName(type);
    if (isArray()) {
        std::cout << "[" << arraySize << "]";
    }
    std::cout << std::endl;
    if (value != nullptr) {
        value->dump();
    }
}
