//
// Created by CanhDo on 2024/11/15.
//

#ifndef TYPE_HPP
#define TYPE_HPP

enum class Type {
    Qubit,
    Complex,
    Bit,
    Int
};

inline static const char *typeNames[] = {
    "Qubit",
    "Complex",
    "Bit",
    "Int"
};

inline const char *getTypeName(Type type) {
    return typeNames[static_cast<int>(type)];
}

inline bool isClassicalType(Type type) {
    return type == Type::Bit || type == Type::Int;
}

// The declared type of a variable
struct TypeInfo {
    Type type;
    int size; // 0 for a scalar, the number of elements for an array
};

#endif//TYPE_HPP
