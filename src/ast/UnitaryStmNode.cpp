//
// Created by CanhDo on 2024/11/20.
//

#include "ast/UnitaryStmNode.hpp"
#include "utility/HashUtil.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>

namespace {
    // format a gate parameter as a program can write it
    std::string formatParam(qc::fp value) {
        if (value == 0) {
            return "0";
        }
        if (value == qc::PI) {
            return "pi";
        }
        if (value == qc::PI_2) {
            return "pi2";
        }
        if (value == qc::PI_4) {
            return "pi4";
        }
        if (value == qc::TAU) {
            return "tau";
        }
        if (value == qc::E) {
            return "e";
        }
        if (!std::isfinite(value)) {
            return std::to_string(value);
        }
        // the fewest significant digits that read back as value
        char buffer[40];
        for (int digits = 1; digits <= 17; digits++) {
            std::snprintf(buffer, sizeof buffer, "%.*e", digits - 1, value);
            if (digits == 17 || std::strtod(buffer, nullptr) == value) {
                break;
            }
        }
        // buffer holds [-]d.ddde±x: move the point by the exponent
        std::string text(buffer);
        const bool negative = text[0] == '-';
        if (negative) {
            text.erase(0, 1);
        }
        const auto exponentPos = text.find('e');
        const int exponent = std::stoi(text.substr(exponentPos + 1));
        std::string mantissa = text.substr(0, exponentPos);
        if (mantissa.size() > 1) {
            mantissa.erase(1, 1);
        }
        const int intDigits = exponent + 1;
        std::string result;
        if (intDigits <= 0) {
            result = "0." + std::string(-intDigits, '0') + mantissa;
        } else if (intDigits >= static_cast<int>(mantissa.size())) {
            result = mantissa + std::string(static_cast<std::size_t>(intDigits) - mantissa.size(), '0');
        } else {
            result = mantissa.substr(0, intDigits) + "." + mantissa.substr(intDigits);
        }
        return negative ? "-" + result : result;
    }
}// namespace

UnitaryStmNode::UnitaryStmNode(int name, qc::OpType type, std::vector<QVarExpNode *> controls,
                               std::vector<QVarExpNode *> targets, std::vector<qc::fp> parameters) : name{name}, type{type}, controls{controls},
                                                                                                targets{targets}, parameters{parameters} {
}

UnitaryStmNode::~UnitaryStmNode() {
    controls.clear();
    targets.clear();
    parameters.clear();
}

std::size_t UnitaryStmNode::getHash() const {
    auto hash = HashUtil::combinedHash(std::hash<int>{}(name), std::hash<int>{}(static_cast<int>(type)));
    for (auto *control: controls) {
        hash = HashUtil::combinedHash(hash, std::hash<QVarExpNode *>{}(control));
    }
    // keeps controls and targets apart: CU[a, b] with one control differs from a gate on targets a, b
    hash = HashUtil::combinedHash(hash, controls.size());
    for (auto *target: targets) {
        hash = HashUtil::combinedHash(hash, std::hash<QVarExpNode *>{}(target));
    }
    for (auto param: parameters) {
        // -0.0 == 0.0, so both must hash alike
        hash = HashUtil::combinedHash(hash, std::hash<qc::fp>{}(param == 0 ? 0 : param));
    }
    return hash;
}

bool UnitaryStmNode::isEqual(const Node &other) const {
    const auto *otherUnitary = dynamic_cast<const UnitaryStmNode *>(&other);
    if (otherUnitary == nullptr) {
        return false;
    }
    return name == otherUnitary->name && type == otherUnitary->type && controls == otherUnitary->controls &&
           targets == otherUnitary->targets && parameters == otherUnitary->parameters;
}

bool UnitaryStmNode::isShared() const {
    return true;
}

const std::vector<QVarExpNode *> &UnitaryStmNode::getControls() const {
    return controls;
}

const std::vector<QVarExpNode *> &UnitaryStmNode::getTargets() const {
    return targets;
}

std::vector<QVarExpNode *> UnitaryStmNode::getOperands() const {
    std::vector<QVarExpNode *> operands(controls);
    operands.insert(operands.end(), targets.begin(), targets.end());
    return operands;
}

std::vector<qc::fp> UnitaryStmNode::getParams() const {
    return parameters;
}

qc::OpType UnitaryStmNode::getOpType() const {
    return type;
}

int UnitaryStmNode::getName() const {
    return name;
}

void UnitaryStmNode::dump(bool recursive) {
    std::cout << "---------------------------------" << std::endl;
    std::cout << "opType: " << qc::toString(type) << std::endl;
    std::cout << "#controls: " << controls.size() << std::endl;
    std::cout << "#targets: " << targets.size() << std::endl;
    printOperation();
    std::cout << std::endl;
    std::cout << "---------------------------------" << std::endl;
}

void UnitaryStmNode::info() {
    printOperation();
    std::cout << ";";
}

void UnitaryStmNode::printOperation() {
    const auto operands = getOperands();
    std::cout << Token::name(name) << "[";
    for (std::size_t i = 0; i < operands.size(); i++) {
        std::cout << (i == 0 ? "" : ", ");
        operands[i]->info();
    }
    std::cout << "]";
    if (!parameters.empty()) {
        std::cout << "(";
        for (std::size_t i = 0; i < parameters.size(); i++) {
            std::cout << (i == 0 ? "" : ", ") << formatParam(parameters[i]);
        }
        std::cout << ")";
    }
}