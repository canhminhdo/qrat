//
// Created by CanhDo on 2024/12/27.
//

#ifndef DDOPERATION_HPP
#define DDOPERATION_HPP

#include "ast/QVarExpNode.hpp"
#include "ast/UnitaryStmNode.hpp"
#include "core/SyntaxProg.hpp"
#include "ir/operations/StandardOperation.hpp"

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
public:
    // the gate on its operands, each a qubit or qubit array element (QVarExpNode)
    inline static UnitaryStmNode *makeOperation(SyntaxProg *prog, GateInfo gateInfo, std::vector<ExpNode *> *vars, std::vector<qc::fp> *params, std::string& errorMsg) {
        std::string opName(gateInfo.token.name());
        std::transform(opName.begin(), opName.end(), opName.begin(), [](unsigned char c) { return std::tolower(c); });
        qc::OpType type = qc::opTypeFromString(opName);
        auto varSymbols = validateOperands(vars, gateInfo.token, errorMsg);
        if (!errorMsg.empty()) return nullptr;
        UnitaryStmNode *unitaryStmNode;
        auto parameters = params == nullptr ? std::vector<qc::fp>{} : *params;
        switch (gateInfo.type) {
            case SINGLE_TARGET_OP_WITH_ONE_PARAM:
                if (!validateOneParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_OP;
            case SINGLE_TARGET_OP_WITH_TWO_PARAM:
                if (!validateTwoParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_OP;
            case SINGLE_TARGET_OP_WITH_THREE_PARAM:
                if (!validateThreeParams(params, errorMsg)) return nullptr;
            case SINGLE_TARGET_OP: {
            SINGLE_TARGET_OP:
                if (!validateOneArgs(vars, errorMsg)) return nullptr;
                unitaryStmNode = new UnitaryStmNode(gateInfo.token.code(), type, {}, varSymbols, parameters);
                break;
            }
            case SINGLE_TARGET_COP_WITH_ONE_PARAM:
                if (!validateOneParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_COP;
            case SINGLE_TARGET_COP_WITH_TWO_PARAM:
                if (!validateTwoParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_COP;
            case SINGLE_TARGET_COP_WITH_THREE_PARAM:
                if (!validateThreeParams(params, errorMsg)) return nullptr;
            case SINGLE_TARGET_COP: {
            SINGLE_TARGET_COP:
                if (!validateTwoArgs(vars, errorMsg)) return nullptr;
                unitaryStmNode = new UnitaryStmNode(gateInfo.token.code(), type, {varSymbols.front()},
                                                    {varSymbols.back()}, parameters);
                break;
            }
            case SINGLE_TARGET_MCOP_WITH_ONE_PARAM:
                if (!validateOneParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_MCOP;
            case SINGLE_TARGET_MCOP_WITH_TWO_PARAM:
                if (!validateTwoParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_MCOP;
            case SINGLE_TARGET_MCOP_WITH_THREE_PARAM:
                if (!validateThreeParams(params, errorMsg)) return nullptr;
                goto SINGLE_TARGET_MCOP;
            case SINGLE_TARGET_MCOP: {
            SINGLE_TARGET_MCOP:
                if (!validateTwoOrMoreArgs(vars, errorMsg)) return nullptr;
                std::vector<QVarExpNode *> controls(varSymbols.begin(), varSymbols.end() - 1);
                unitaryStmNode = new UnitaryStmNode(gateInfo.token.code(), type, controls, {varSymbols.back()},
                                                    parameters);
                break;
            }
            case TWO_TARGET_OP_WITH_ONE_PARAM:
                if (!validateOneParams(params, errorMsg)) return nullptr;
                goto TWO_TARGET_OP;
            case TWO_TARGET_OP_WITH_TWO_PARAM:
                if (!validateTwoParams(params, errorMsg)) return nullptr;
                goto TWO_TARGET_OP;
            case TWO_TARGET_OP: {
            TWO_TARGET_OP:
                if (!validateTwoArgs(vars, errorMsg)) return nullptr;
                unitaryStmNode = new UnitaryStmNode(gateInfo.token.code(), type, {},
                                                    varSymbols, parameters);
                break;
            }
            case TWO_TARGET_COP_WITH_ONE_PARAM:
                if (!validateOneParams(params, errorMsg)) return nullptr;
                goto TWO_TARGET_COP;
            case TWO_TARGET_COP_WITH_TWO_PARAM:
                if (!validateTwoParams(params, errorMsg)) return nullptr;
                goto TWO_TARGET_COP;
            case TWO_TARGET_COP: {
            TWO_TARGET_COP:
                if (!validateThreeArgs(vars, errorMsg)) return nullptr;
                std::vector<QVarExpNode *> targets(varSymbols.end() - 2, varSymbols.end());
                unitaryStmNode = new UnitaryStmNode(gateInfo.token.code(), type, {varSymbols.front()}, targets,
                                                    parameters);
                break;
            }
            case TWO_TARGET_MCOP_WITH_ONE_PARAM:
                if (!validateOneParams(params, errorMsg)) return nullptr;
                goto TWO_TARGET_MCOP;
            case TWO_TARGET_MCOP_WITH_TWO_PARAM:
                if (!validateTwoParams(params, errorMsg)) return nullptr;
                goto TWO_TARGET_MCOP;
            case TWO_TARGET_MCOP: {
            TWO_TARGET_MCOP:
                if (!validateThreeOrMoreArgs(vars, errorMsg)) return nullptr;
                std::vector<QVarExpNode *> controls(varSymbols.begin(), varSymbols.end() - 2);
                std::vector<QVarExpNode *> targets(varSymbols.end() - 2, varSymbols.end());
                unitaryStmNode = new UnitaryStmNode(gateInfo.token.code(), type, controls, targets, parameters);
                break;
            }
        }
        return unitaryStmNode;
    }

    inline static bool validateOneParams(std::vector<qc::fp> *params, std::string &errorMsg) {
        if (params == nullptr || params->size() != 1) {
            std::cout << "\e[31mInvalid number of parameters for the operation\e[0m" << std::endl;
            return false;
        }
        return true;
    }

    inline static bool validateTwoParams(std::vector<qc::fp> *params, std::string &errorMsg) {
        if (params == nullptr || params->size() != 2) {
            std::cout << "\e[31mInvalid number of parameters for the operation\e[0m" << std::endl;
            return false;
        }
        return true;
    }

    inline static bool validateThreeParams(std::vector<qc::fp> *params, std::string &errorMsg) {
        if (params == nullptr || params->size() != 3) {
            std::cout << "\e[31mInvalid number of parameters for the operation\e[0m" << std::endl;
            return false;
        }
        return true;
    }

    inline static bool validateOneArgs(std::vector<ExpNode *> *vars, std::string &errorMsg) {
        if (vars->size() != 1) {
            errorMsg = "The number of variables should be one for the operation";
            return false;
        }
        return true;
    }

    inline static bool validateTwoArgs(std::vector<ExpNode *> *vars, std::string &errorMsg) {
        if (vars->size() != 2) {
            errorMsg = "The number of variables should be two for the operation";
            return false;
        }
        return true;
    }

    inline static bool validateThreeArgs(std::vector<ExpNode *> *vars, std::string &errorMsg) {
        if (vars->size() != 3) {
            errorMsg = "The number of variables should be three for the operation";
            return false;
        }
        return true;
    }

    inline static bool validateTwoOrMoreArgs(std::vector<ExpNode *> *vars, std::string &errorMsg) {
        if (vars->size() < 2) {
            errorMsg = "The number of variables should be less than two for the operation";
            return false;
        }
        return true;
    }

    inline static bool validateThreeOrMoreArgs(std::vector<ExpNode *> *vars, std::string &errorMsg) {
        if (vars->size() < 3) {
            errorMsg = "The number of variables should be less than three for the operation";
            return false;
        }
        return true;
    }

    inline static std::vector<QVarExpNode *> validateOperands(std::vector<ExpNode *> *vars, const Token &gate, std::string &errorMsg) {
        std::vector<QVarExpNode *> operands;
        for (auto *var: *vars) {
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
