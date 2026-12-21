//
// Created by CanhDo on 2026/12/15.
//

#include "core/ClassicalEval.hpp"
#include "ast/NumExpNode.hpp"
#include "ast/OpExpNode.hpp"
#include "core/ClassicalError.hpp"
#include "core/Token.hpp"
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
    constexpr int minInt = std::numeric_limits<int>::min();

    [[noreturn]] void overflow() {
        throw ClassicalError("Integer overflow");
    }

    // the slot of the scalar or array element in the classical state, after checking the index
    std::size_t slotOf(CVarExpNode *target, const CState &c) {
        auto *var = target->getVar();
        if (target->getIndex() == nullptr) {
            return static_cast<std::size_t>(var->getSlot());
        }
        const auto index = classical::eval(target->getIndex(), c);
        if (index < 0 || index >= var->getArraySize()) {
            throw ClassicalError("Index " + std::to_string(index) + " is out of range for " +
                                 Token::name(var->getName()) + " (size " + std::to_string(var->getArraySize()) + ")");
        }
        return static_cast<std::size_t>(var->getSlot()) + static_cast<std::size_t>(index);
    }

    // the name of the scalar or array element at the slot, for messages
    std::string slotName(VarSymbol *var, std::size_t slot) {
        std::string name = Token::name(var->getName());
        if (var->isArray()) {
            name += "[" + std::to_string(slot - static_cast<std::size_t>(var->getSlot())) + "]";
        }
        return name;
    }

    int evalOp(OpExpNode *op, const CState &c) {
        switch (op->getType()) {
            case OpExpType::MINUS: {
                const auto value = classical::eval(op->getRight(), c);
                if (value == minInt) {
                    overflow();
                }
                return -value;
            }
            case OpExpType::NOT:
                return classical::eval(op->getRight(), c) == 0 ? 1 : 0;
            case OpExpType::AND:
                return classical::eval(op->getLeft(), c) != 0 && classical::eval(op->getRight(), c) != 0 ? 1 : 0;
            case OpExpType::OR:
                return classical::eval(op->getLeft(), c) != 0 || classical::eval(op->getRight(), c) != 0 ? 1 : 0;
            default:
                break;
        }
        const auto a = classical::eval(op->getLeft(), c);
        const auto b = classical::eval(op->getRight(), c);
        int result = 0;
        switch (op->getType()) {
            case OpExpType::ADD:
                if (__builtin_add_overflow(a, b, &result)) {
                    overflow();
                }
                return result;
            case OpExpType::SUB:
                if (__builtin_sub_overflow(a, b, &result)) {
                    overflow();
                }
                return result;
            case OpExpType::MUL:
                if (__builtin_mul_overflow(a, b, &result)) {
                    overflow();
                }
                return result;
            case OpExpType::DIV:
                if (b == 0) {
                    throw ClassicalError("Division by zero");
                }
                if (a == minInt && b == -1) {
                    overflow();
                }
                return a / b;
            case OpExpType::MOD:
                if (b == 0) {
                    throw ClassicalError("Modulo by zero");
                }
                // the remainder is 0, but a % b would overflow
                return b == -1 ? 0 : a % b;
            case OpExpType::EQ:
                return a == b ? 1 : 0;
            case OpExpType::NE:
                return a != b ? 1 : 0;
            case OpExpType::LT:
                return a < b ? 1 : 0;
            case OpExpType::LE:
                return a <= b ? 1 : 0;
            case OpExpType::GT:
                return a > b ? 1 : 0;
            case OpExpType::GE:
                return a >= b ? 1 : 0;
            default:
                throw std::logic_error("Unsupported operator in a classical expression");
        }
    }

    // the slot an assignment writes and the value it writes there, both evaluated on c
    std::pair<std::size_t, int> evalAssign(AssignStmNode *stm, const CState &c) {
        try {
            auto *var = stm->getTarget()->getVar();
            const auto slot = slotOf(stm->getTarget(), c);
            const auto value = classical::eval(stm->getValue(), c);
            if (var->getType() == Type::Bit && value != 0 && value != 1) {
                throw ClassicalError("A bit takes 0 or 1, but " + slotName(var, slot) + " is assigned " +
                                     std::to_string(value));
            }
            return {slot, value};
        } catch (ClassicalError &e) {
            e.setStm(stm);
            throw;
        }
    }
}// namespace

int classical::eval(ExpNode *exp, const CState &c) {
    if (auto *num = dynamic_cast<NumExpNode *>(exp); num != nullptr) {
        return num->getIntVal();
    }
    if (auto *var = dynamic_cast<CVarExpNode *>(exp); var != nullptr) {
        return c.get(slotOf(var, c));
    }
    if (auto *op = dynamic_cast<OpExpNode *>(exp); op != nullptr) {
        return evalOp(op, c);
    }
    throw std::logic_error("Unsupported classical expression");
}

CState classical::assign(AssignStmNode *stm, CState c, CStateTable &table) {
    const auto [slot, value] = evalAssign(stm, c);
    return table.set(c, slot, value);
}

void classical::assignInPlace(AssignStmNode *stm, std::vector<int> &values) {
    const auto [slot, value] = evalAssign(stm, CState(&values));
    values[slot] = value;
}

CState classical::storeOutcome(MeasAssignStmNode *stm, CState c, int outcome, CStateTable &table) {
    if (!stm->hasTarget()) {
        return c;
    }
    try {
        return table.set(c, slotOf(stm->getTarget(), c), outcome);
    } catch (ClassicalError &e) {
        e.setStm(stm);
        throw;
    }
}

void classical::storeOutcomeInPlace(MeasAssignStmNode *stm, std::vector<int> &values, int outcome) {
    if (!stm->hasTarget()) {
        return;
    }
    try {
        values[slotOf(stm->getTarget(), CState(&values))] = outcome;
    } catch (ClassicalError &e) {
        e.setStm(stm);
        throw;
    }
}

bool classical::holds(StmNode *stm, ExpNode *cond, const CState &c) {
    try {
        return eval(cond, c) != 0;
    } catch (ClassicalError &e) {
        e.setStm(stm);
        throw;
    }
}
