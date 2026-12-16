//
// Created by CanhDo on 2024/11/19.
//

#include "ast/NumExpNode.hpp"

#include <cerrno>
#include <cstdlib>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <iostream>
#include <string>

#include "utility/HashUtil.hpp"

NumExpNode::NumExpNode(NumType numType, const char *valStr) : type(numType) {
    if (type == NumType::INT) {
        errno = 0;
        const long value = std::strtol(valStr, nullptr, 10);
        if (errno == ERANGE || value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
            throw std::out_of_range("Integer " + std::string(valStr) + " is out of the int range");
        }
        val.intV = static_cast<int>(value);
    } else if (type == NumType::REAL) {
        val.floatV = atof(valStr);
    } else {
        throw std::invalid_argument("Unsupported NumType");
    }
}

NumExpNode::NumExpNode(double value) : type(NumType::REAL) {
    val.floatV = value;
}

NumExpNode::NumExpNode(long numerator, long denominator) : type(NumType::RATIONAL) {
    if (denominator == 0) {
        throw std::invalid_argument("Division by zero in a rational number");
    }
    if (denominator < 0) {
        numerator = -numerator;
        denominator = -denominator;
    }
    const long g = std::gcd(numerator, denominator);
    num = numerator / g;
    den = denominator / g;
    val.floatV = static_cast<double>(num) / static_cast<double>(den);
}

std::size_t NumExpNode::getHash() const {
    auto hash = HashUtil::combinedHash(seed, std::hash<int>{}(static_cast<int>(type)));
    switch (type) {
        case NumType::INT:
            return HashUtil::combinedHash(hash, std::hash<int>{}(val.intV));
        case NumType::REAL:
            return HashUtil::combinedHash(hash, std::hash<double>{}(val.floatV == 0 ? 0.0 : val.floatV));
        case NumType::RATIONAL:
            return HashUtil::combinedHash(HashUtil::combinedHash(hash, std::hash<long>{}(num)), std::hash<long>{}(den));
        default:
            throw std::invalid_argument("Unsupported NumType");
    }
}

bool NumExpNode::isEqual(const Node &other) const {
    const auto *otherNum = dynamic_cast<const NumExpNode *>(&other);
    if (!otherNum) {
        return false;
    }
    if (type != otherNum->type) {
        return false;
    }
    switch (type) {
        case NumType::INT:
            return val.intV == otherNum->val.intV;
        case NumType::REAL:
            // return std::fabs(val.floatV - otherNum->val.floatV) < 1e-6;
            return val.floatV == otherNum->val.floatV;
        case NumType::RATIONAL:
            return num == otherNum->num && den == otherNum->den;
        default:
            throw std::invalid_argument("Unsupported NumType");
    }
}

NumType NumExpNode::getType() const {
    return type;
}

bool NumExpNode::isInt() {
    return type == NumType::INT;
}

int NumExpNode::getIntVal() const {
    return val.intV;
}

double NumExpNode::getFloatVal() const {
    return val.floatV;
}

long NumExpNode::getNumerator() const {
    return type == NumType::INT ? val.intV : num;
}

long NumExpNode::getDenominator() const {
    return type == NumType::INT ? 1 : den;
}

bool NumExpNode::isZeroOrOne() const {
    if (type == NumType::INT) {
        return val.intV == 0 || val.intV == 1;
    } else if (type == NumType::REAL || type == NumType::RATIONAL) {
        return val.floatV == 0.0 || val.floatV == 1.0;
    } else {
        throw std::invalid_argument("Unsupported NumType");
    }
}

void NumExpNode::negate() {
    switch (type) {
        case NumType::INT:
            val.intV = -val.intV;
            break;
        case NumType::REAL:
            val.floatV = -val.floatV;
            break;
        case NumType::RATIONAL:
            num = -num;
            val.floatV = -val.floatV;
            break;
    }
}

bool NumExpNode::isZero() const {
    if (type == NumType::INT) {
        return val.intV == 0;
    } else if (type == NumType::REAL || type == NumType::RATIONAL) {
        return val.floatV == 0.0;
    } else {
        throw std::invalid_argument("Unsupported NumType");
    }
}

bool NumExpNode::isOne() const {
    if (type == NumType::INT) {
        return val.intV == 1;
    } else if (type == NumType::REAL || type == NumType::RATIONAL) {
        return val.floatV == 1.0;
    } else {
        throw std::invalid_argument("Unsupported NumType");
    }
}

void NumExpNode::dump(bool recursive) {
    if (type == NumType::INT) {
        std::cout << val.intV << std::endl;
    } else if (type == NumType::REAL) {
        std::cout << val.floatV << std::endl;
    } else if (type == NumType::RATIONAL) {
        std::cout << num << "/" << den << std::endl;
    } else {
        throw std::invalid_argument("Unsupported NumType");
    }
}

void NumExpNode::info() {
    if (type == NumType::INT) {
        std::cout << val.intV;
    } else if (type == NumType::REAL) {
        std::cout << val.floatV;
    } else if (type == NumType::RATIONAL) {
        std::cout << num << "/" << den;
    } else {
        throw std::invalid_argument("Unsupported NumType");
    }
}