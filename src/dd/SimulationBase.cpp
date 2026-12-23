//
// Created by CanhDo on 2026/07/20.
//

#include "dd/SimulationBase.hpp"
#include "ast/BoolExpNode.hpp"
#include "ast/KetExpNode.hpp"
#include "ast/OpExpNode.hpp"
#include "core/Token.hpp"
#include "core/VarSymbol.hpp"
#include "dd/SubspaceAlgebra.hpp"
#include "Configuration.hpp"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {
    bool isNegationOf(ExpNode *a, ExpNode *b) {
        auto *op = dynamic_cast<OpExpNode *>(a);
        return op != nullptr && op->getType() == OpExpType::NOT && op->getRight() == b;
    }

    bool isDiagonalAtom(PropExpNode *propNode) {
        auto *ket = dynamic_cast<KetExpNode *>(propNode->getExpr());
        return propNode->getVars().size() == 1 && ket != nullptr &&
               (ket->getType() == KetType::KET_ZERO || ket->getType() == KetType::KET_ONE);
    }

    bool disjoint(const std::vector<int> &a, const std::vector<int> &b) {
        // both sorted
        auto i = a.begin();
        auto j = b.begin();
        while (i != a.end() && j != b.end()) {
            if (*i == *j) {
                return false;
            }
            *i < *j ? ++i : ++j;
        }
        return true;
    }

    std::vector<int> unionOf(const std::vector<int> &a, const std::vector<int> &b) {
        std::vector<int> u;
        std::set_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(u));
        return u;
    }

    // Orders qubit names by the part before the first digit, then by the number that starts there (a name without
    // one comes first), then by the whole name: q0 < q1 < q2 < q10, and q < q1.
    bool qubitNameLess(const std::string &a, const std::string &b) {
        auto isDigit = [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; };
        const auto itA = std::find_if(a.begin(), a.end(), isDigit);
        const auto itB = std::find_if(b.begin(), b.end(), isDigit);
        const std::string prefixA(a.begin(), itA);
        const std::string prefixB(b.begin(), itB);
        if (prefixA != prefixB) {
            return prefixA < prefixB;
        }
        // the numbers as digit strings without leading zeros, compared by value without overflow
        auto number = [&](std::string::const_iterator it, std::string::const_iterator end) {
            const auto last = std::find_if_not(it, end, isDigit);
            it = std::find_if(it, last, [](char c) { return c != '0'; });
            return std::string(it, last);
        };
        const std::string numA = number(itA, a.end());
        const std::string numB = number(itB, b.end());
        if (numA.size() != numB.size()) {
            return numA.size() < numB.size();
        }
        if (numA != numB) {
            return numA < numB;
        }
        return a < b;
    }
}// namespace

SimulationBase::SimulationBase(SyntaxProg *prog) : prog{prog}, nqubits{prog->getNqubits()} {
    mt.seed(Configuration::seed);
    initQVarMap();
}

void SimulationBase::initQVarMap() {
    std::vector<VarSymbol *> vars = prog->getQVars();
    // Sort by name, comparing the first run of digits numerically (q2 before q10).
    std::sort(vars.begin(), vars.end(), [](VarSymbol *v1, VarSymbol *v2) {
        return qubitNameLess(Token::name(v1->getName()), Token::name(v2->getName()));
    });
    // the elements of an array take consecutive positions in index order
    int position = 0;
    for (auto *var: vars) {
        const std::string name = Token::name(var->getName());
        qVarMap.insert({var->getName(), position});
        for (int element = 0; element < var->getNumSlots(); element++) {
            revQVarMap.insert({position + element, var->isArray() ? name + "[" + std::to_string(element) + "]" : name});
        }
        position += var->getNumSlots();
    }
}

void SimulationBase::printQubitOrder() const {
    std::cout << "Qubit positions:\n";
    for (const auto &[position, name]: revQVarMap) {
        std::cout << position << " -> " << name << '\n';
    }
    std::cout.flush();
}

qc::Qubit SimulationBase::getQubit(const VarSymbol *var, int element) const {
    assert(element >= 0 && element < var->getNumSlots());
    return static_cast<qc::Qubit>(qVarMap.at(var->getName()) + element);
}

qc::Qubit SimulationBase::getQubit(const QVarExpNode *ref) const {
    return getQubit(ref->getVar(), ref->constIndex());
}

void SimulationBase::initProperty(ExpNode *expNode) {
    compile(expNode);
}

void SimulationBase::initProperty2() {
    for (auto &prop: prog->getPropTab().getPropTab()) {
        compile(prop.second);
    }
}

bool SimulationBase::test(const QState &v, ExpNode *expNode) {
    return testProjector(v, compile(expNode).proj);
}

// Compiles a formula bottom-up to the projector onto the closed subspace it
// denotes, memoized per (hash-consed) node:
//   true -> I, false -> 0, atom / span -> its projector,
//   not A -> I - P_A (the orthocomplement, always exact),
//   A and B / A or B -> P_A P_B / P_A + P_B - P_A P_B when P_A and P_B
//   commute; otherwise the backend's projGeneral computes the meet / join on
//   the local space of the union support (Zassenhaus when exact, the sine
//   method in floating point).
const SimulationBase::CompiledProp &SimulationBase::compile(ExpNode *expNode) {
    if (auto it = propCache.find(expNode); it != propCache.end()) {
        return it->second;
    }
    CompiledProp result;
    if (auto *boolExp = dynamic_cast<BoolExpNode *>(expNode)) {
        switch (boolExp->getVal()) {
            case BoolType::TRUE:
                result = {{}, projIdentity(), true};
                break;
            case BoolType::FALSE:
                result = {{}, projZero(), true};
                break;
            default:
                throw std::runtime_error("Unsupported boolean expression");
        }
    } else if (auto *propNode = dynamic_cast<PropExpNode *>(expNode)) {
        std::vector<int> support;
        for (auto *ref: propNode->getVars()) {
            support.push_back(static_cast<int>(getQubit(ref)));
        }
        std::sort(support.begin(), support.end());
        result = {support, projAtom(propNode), isDiagonalAtom(propNode)};
    } else if (auto *spanNode = dynamic_cast<SpanExpNode *>(expNode)) {
        std::vector<int> support;
        for (auto *ref: spanNode->getVars()) {
            support.push_back(static_cast<int>(getQubit(ref)));
        }
        std::sort(support.begin(), support.end());
        result = {support, projSpan(spanNode), spanNode->isDiagonal()};
    } else if (auto *opExpNode = dynamic_cast<OpExpNode *>(expNode)) {
        switch (opExpNode->getType()) {
            case OpExpType::NOT:
                result = complement(compile(opExpNode->getRight()));
                break;
            case OpExpType::AND:
            case OpExpType::OR: {
                const bool meet = opExpNode->getType() == OpExpType::AND;
                auto *left = opExpNode->getLeft();
                auto *right = opExpNode->getRight();
                // references into an unordered_map stay valid when later inserts rehash it
                const auto &l = compile(left);
                const auto &r = compile(right);
                if (left == right) {
                    // A and A = A or A = A
                    result = l;
                } else if (isNegationOf(left, right) || isNegationOf(right, left)) {
                    // A and not A = 0, A or not A = I
                    result = {unionOf(l.support, r.support), meet ? projZero() : projIdentity(), true};
                } else {
                    result = meetOrJoin(l, r, meet);
                }
                break;
            }
            default:
                throw std::runtime_error("Unsupported property operator");
        }
    } else {
        throw std::runtime_error("Unsupported property expression");
    }
    keepProjector(result.proj);
    return propCache.emplace(expNode, std::move(result)).first->second;
}

SimulationBase::CompiledProp SimulationBase::complement(const CompiledProp &a) {
    return {a.support, projAdd(projIdentity(), projNegate(a.proj)), a.diagonal};
}

SimulationBase::CompiledProp SimulationBase::meetOrJoin(const CompiledProp &a, const CompiledProp &b, bool meet) {
    // Projectors on disjoint qubits, or both diagonal, commute without any DD
    // work. Otherwise C = P_A P_B commutes iff C is Hermitian, since C^dagger = P_B P_A.
    auto product = projMultiply(a.proj, b.proj);
    const bool commute = disjoint(a.support, b.support) || (a.diagonal && b.diagonal) ||
                         projEqual(product, projAdjoint(product));
    if (!commute) {
        // the general path: linear algebra on the local space of the union support
        auto support = unionOf(a.support, b.support);
        if (support.size() > subspace::maxDenseSupport) {
            throw std::runtime_error(
                std::string("Error: '") + (meet ? "and" : "or") + "' of non-commuting subspaces on " +
                std::to_string(support.size()) + " qubits exceeds the dense limit of " +
                std::to_string(subspace::maxDenseSupport));
        }
        return {support, projGeneral(a.proj, b.proj, support, meet), false};
    }
    auto proj = meet ? product : projAdd(projAdd(a.proj, b.proj), projNegate(product));
    return {unionOf(a.support, b.support), proj, a.diagonal && b.diagonal};
}
