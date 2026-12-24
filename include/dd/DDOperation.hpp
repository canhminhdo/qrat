//
// Created by CanhDo on 2024/12/27.
//

#ifndef DDOPERATION_HPP
#define DDOPERATION_HPP

#include "ast/QVarExpNode.hpp"
#include "ast/UnitaryStmNode.hpp"
#include "core/Token.hpp"
#include "ir/operations/OpType.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

enum OperationType {
    SINGLE_TARGET_OP,
    SINGLE_TARGET_OP_WITH_ONE_PARAM,
    SINGLE_TARGET_OP_WITH_TWO_PARAM,
    SINGLE_TARGET_OP_WITH_THREE_PARAM,
    SINGLE_TARGET_COP,
    SINGLE_TARGET_COP_WITH_ONE_PARAM,
    SINGLE_TARGET_COP_WITH_TWO_PARAM,
    SINGLE_TARGET_COP_WITH_THREE_PARAM,
    SINGLE_TARGET_MCOP,
    SINGLE_TARGET_MCOP_WITH_ONE_PARAM,
    SINGLE_TARGET_MCOP_WITH_TWO_PARAM,
    SINGLE_TARGET_MCOP_WITH_THREE_PARAM,
    TWO_TARGET_OP,
    TWO_TARGET_OP_WITH_ONE_PARAM,
    TWO_TARGET_OP_WITH_TWO_PARAM,
    TWO_TARGET_COP,
    TWO_TARGET_COP_WITH_ONE_PARAM,
    TWO_TARGET_COP_WITH_TWO_PARAM,
    TWO_TARGET_MCOP,
    TWO_TARGET_MCOP_WITH_ONE_PARAM,
    TWO_TARGET_MCOP_WITH_TWO_PARAM
};

struct GateInfo {
    Token token;
    OperationType type;
};

class DDOperation {
    enum class Controls { None, Single, Multiple };

    struct Signature {
        Controls controls;
        std::size_t targets;
        std::size_t parameters;
    };

    // The lexer distinguishes the three control forms
    static Signature signature(OperationType type) {
        switch (type) {
            case SINGLE_TARGET_OP:                  return {Controls::None, 1, 0};
            case SINGLE_TARGET_OP_WITH_ONE_PARAM:   return {Controls::None, 1, 1};
            case SINGLE_TARGET_OP_WITH_TWO_PARAM:   return {Controls::None, 1, 2};
            case SINGLE_TARGET_OP_WITH_THREE_PARAM: return {Controls::None, 1, 3};
            case SINGLE_TARGET_COP:                  return {Controls::Single, 1, 0};
            case SINGLE_TARGET_COP_WITH_ONE_PARAM:   return {Controls::Single, 1, 1};
            case SINGLE_TARGET_COP_WITH_TWO_PARAM:   return {Controls::Single, 1, 2};
            case SINGLE_TARGET_COP_WITH_THREE_PARAM: return {Controls::Single, 1, 3};
            case SINGLE_TARGET_MCOP:                  return {Controls::Multiple, 1, 0};
            case SINGLE_TARGET_MCOP_WITH_ONE_PARAM:   return {Controls::Multiple, 1, 1};
            case SINGLE_TARGET_MCOP_WITH_TWO_PARAM:   return {Controls::Multiple, 1, 2};
            case SINGLE_TARGET_MCOP_WITH_THREE_PARAM: return {Controls::Multiple, 1, 3};
            case TWO_TARGET_OP:                  return {Controls::None, 2, 0};
            case TWO_TARGET_OP_WITH_ONE_PARAM:   return {Controls::None, 2, 1};
            case TWO_TARGET_OP_WITH_TWO_PARAM:   return {Controls::None, 2, 2};
            case TWO_TARGET_COP:                  return {Controls::Single, 2, 0};
            case TWO_TARGET_COP_WITH_ONE_PARAM:   return {Controls::Single, 2, 1};
            case TWO_TARGET_COP_WITH_TWO_PARAM:   return {Controls::Single, 2, 2};
            case TWO_TARGET_MCOP:                  return {Controls::Multiple, 2, 0};
            case TWO_TARGET_MCOP_WITH_ONE_PARAM:   return {Controls::Multiple, 2, 1};
            case TWO_TARGET_MCOP_WITH_TWO_PARAM:   return {Controls::Multiple, 2, 2};
        }
        return {Controls::None, 0, 0};
    }

    // MQT represents controls separately. Keep the original token for
    // diagnostics and for printing the statement in a path.
    static std::string baseName(std::string name, Controls controls) {
        if (controls == Controls::Single) {
            name.erase(0, 1);
        } else if (controls == Controls::Multiple) {
            name.erase(0, 2);
        }
        if (name == "XXminusYY") {
            return "xx_minus_yy";
        }
        if (name == "XXplusYY") {
            return "xx_plus_yy";
        }
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
        return name;
    }

public:
    static UnitaryStmNode *makeOperation(GateInfo gate, const std::vector<ExpNode *> &vars,
                                         const std::vector<qc::fp> &params, std::string &errorMsg) {
        const auto spec = signature(gate.type);
        const std::string name = gate.token.name();
        auto op = qc::OpType::None;
        try {
            op = qc::opTypeFromString(baseName(name, spec.controls));
        } catch (const std::invalid_argument &) {
            // not a gate of MQT, reported below
        }
        if (spec.targets == 0 || op == qc::OpType::None) {
            errorMsg = "Unsupported operation " + name;
            return nullptr;
        }
        auto operands = validateOperands(vars, gate.token, errorMsg);
        if (!errorMsg.empty()) {
            return nullptr;
        }
        if (params.size() != spec.parameters) {
            errorMsg = name + " expects " + std::to_string(spec.parameters) +
                       (spec.parameters == 1 ? " parameter" : " parameters") + ", got " + std::to_string(params.size());
            return nullptr;
        }
        const auto required = spec.targets + (spec.controls == Controls::None ? 0 : 1);
        const bool multiple = spec.controls == Controls::Multiple;
        if (operands.size() < required || (!multiple && operands.size() != required)) {
            errorMsg = name + " expects " + (multiple ? "at least " : "") + std::to_string(required) +
                       (required == 1 ? " qubit" : " qubits") + ", got " + std::to_string(operands.size());
            return nullptr;
        }
        const auto firstTarget = operands.end() - static_cast<std::ptrdiff_t>(spec.targets);
        return new UnitaryStmNode(gate.token.code(), op, {operands.begin(), firstTarget},
                                  {firstTarget, operands.end()}, params);
    }

private:
    static std::vector<QVarExpNode *> validateOperands(const std::vector<ExpNode *> &vars, const Token &gate,
                                                       std::string &errorMsg) {
        std::vector<QVarExpNode *> operands;
        for (auto *var: vars) {
            auto *operand = static_cast<QVarExpNode *>(var);
            if (operand->isConstant()) {
                for (auto *other: operands) {
                    if (other->isConstant() && other->getVar() == operand->getVar() &&
                        other->constIndex() == operand->constIndex()) {
                        std::string name = Token::name(operand->getVar()->getName());
                        if (operand->getIndex() != nullptr) {
                            name += "[" + std::to_string(operand->constIndex()) + "]";
                        }
                        errorMsg = "Qubit " + name + " is used twice in " + gate.name();
                        return {};
                    }
                }
            }
            operands.push_back(operand);
        }
        return operands;
    }
};

#endif//DDOPERATION_HPP
