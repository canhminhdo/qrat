//
// Created by CanhDo on 2024/11/19.
//

#ifndef VARIABLESYMBOL_HPP
#define VARIABLESYMBOL_HPP

#include "ast/Node.hpp"
#include "core/Symbol.hpp"
#include "core/type.hpp"
#include <cstdint>
#include <vector>

class VarSymbol : public Symbol {
public:
    VarSymbol(int name, Type type, Node *value = nullptr, int arraySize = 0, int slot = -1);

    ~VarSymbol() = default;

    int getName() const override;

    Type getType() const;

    void setValue(Node *value);

    Node* getValue();

    bool isQVar() const;

    bool isCVar() const;

    // for classical variables: 0 for a scalar, the number of elements for an array
    int getArraySize() const;

    bool isArray() const;

    // the number of slots the variable takes in the classical state: 1 for a scalar
    int getNumSlots() const;

    // for classical variables: the index of the first slot in the classical state, -1 for a qubit
    int getSlot() const;

    // for classical variables: the initial value of every element, 0 unless initialized
    const std::vector<std::int64_t> &getInitValues() const;

    void setInitValue(int element, std::int64_t value);

    void setInitValues(const std::vector<std::int64_t> &values);

    void dump() const override;

private:
    int name;
    Type type;
    Node *value;
    int arraySize;
    int slot;
    std::vector<std::int64_t> initValues;
};

#endif//VARIABLESYMBOL_HPP
