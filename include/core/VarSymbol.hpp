//
// Created by CanhDo on 2024/11/19.
//

#ifndef VARIABLESYMBOL_HPP
#define VARIABLESYMBOL_HPP

#include "ast/Node.hpp"
#include "core/Symbol.hpp"
#include "core/type.hpp"
#include <vector>

class VarSymbol : public Symbol {
public:
    VarSymbol(int name, Type type, int arraySize = 0, int slot = -1);

    ~VarSymbol() = default;

    int getName() const override;

    Type getType() const;

    bool isQVar() const;

    bool isCVar() const;

    // 0 for a scalar, the number of elements for an array (of bits, ints or qubits)
    int getArraySize() const;

    bool isArray() const;

    // the number of slots a classical variable takes in the classical state, or
    // the number of qubits a qubit variable takes in the quantum state
    int getNumSlots() const;

    // for classical variables: the index of the first slot in the classical state, -1 for a qubit
    int getSlot() const;

    // for classical variables: the initial value of every element, 0 unless initialized
    const std::vector<int> &getInitValues() const;

    void setInitValue(int element, int value);

    void setInitValues(const std::vector<int> &values);

    // for qubit variables: the initial value of an element (a one-qubit ket or random), null for |0>
    Node *getQInitValue(int element) const;

    void setQInitValue(int element, Node *value);

    void dump() const override;

private:
    int name;
    Type type;
    int arraySize;
    int slot;
    std::vector<int> initValues;
    std::vector<Node *> qInitValues;
};

#endif//VARIABLESYMBOL_HPP
