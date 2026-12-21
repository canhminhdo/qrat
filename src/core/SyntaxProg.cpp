//
// Created by CanhDo on 2024/11/15.
//


#include "core/SyntaxProg.hpp"
#include "core/ConstSymbol.hpp"
#include "core/VarSymbol.hpp"
#include <iostream>

SyntaxProg::SyntaxProg(Token prog) {
    name = prog.code();
    nqubits = 0;
    ncslots = 0;
    stmSeq = nullptr;
}

SyntaxProg::~SyntaxProg() {
    delete stmSeq;
}

std::string SyntaxProg::addVarDecl(TokenList *variables, TypeInfo typeInfo) {
    for (auto variable: *variables) {
        if (isClassicalType(typeInfo.type)) {
            // classical variables take consecutive slots of the classical state in declaration order
            const std::size_t numSlots = typeInfo.size > 0 ? static_cast<std::size_t>(typeInfo.size) : 1;
            if (ncslots + numSlots > maxCSlots) {
                return "A program can have at most " + std::to_string(maxCSlots) +
                       " classical values (scalars and array elements)";
            }
            auto *var = symTab.addVarSymbol(variable.code(), typeInfo.type, typeInfo.size,
                                            static_cast<int>(ncslots));
            if (var == nullptr) {
                return std::string(variable.name()) + " is already declared";
            }
            ncslots += numSlots;
        } else if (typeInfo.type == Type::Qubit) {
            // a qubit array takes one qubit per element
            const std::size_t numQubits = typeInfo.size > 0 ? static_cast<std::size_t>(typeInfo.size) : 1;
            if (nqubits + numQubits > maxQubits) {
                return "A program can have at most " + std::to_string(maxQubits) +
                       " qubits (scalars and array elements)";
            }
            if (symTab.addVarSymbol(variable.code(), typeInfo.type, typeInfo.size) == nullptr) {
                return std::string(variable.name()) + " is already declared";
            }
            nqubits += numQubits;
        } else {
            if (symTab.addVarSymbol(variable.code(), typeInfo.type) == nullptr) {
                return std::string(variable.name()) + " is already declared";
            }
        }
    }
    return "";
}

std::string SyntaxProg::addConstDecl(TokenList *constants, Type type) {
    for (auto constant: *constants) {
        if (!symTab.addConstSymbol(constant.code(), type)) {
            return std::string(constant.name()) + " is already declared";
        }
    }
    return "";
}

void SyntaxProg::addStmSeq(StmSeq *stmSeq) {
    this->stmSeq = stmSeq;
    // compile the control flow once; the search reads successors from this table
    cfg.build(stmSeq);
}

StmSeq *SyntaxProg::getStmSeq() const {
    return stmSeq;
}

const ControlFlowGraph &SyntaxProg::getCfg() const {
    return cfg;
}

int SyntaxProg::getName() const {
    return name;
}

bool SyntaxProg::hasVarSymbol(const Token &token) {
    if (auto *varPtr = dynamic_cast<VarSymbol *>(symTab.lookup(token.code()))) {
        return true;
    }
    return false;
}

bool SyntaxProg::hasConstSymbol(const Token &token) {
    if (auto *constPtr = dynamic_cast<ConstSymbol *>(symTab.lookup(token.code()))) {
        return true;
    }
    return false;
}

VarSymbol *SyntaxProg::lookupVar(const Token &token) {
    return dynamic_cast<VarSymbol *>(symTab.lookup(token.code()));
}

bool SyntaxProg::isQVar(const Token &token) {
    auto *var = lookupVar(token);
    return var != nullptr && var->isQVar();
}

Symbol *SyntaxProg::lookup(const Token &token) {
    return symTab.lookup(token.code());
}

void SyntaxProg::addProp(Token name, ExpNode *value) {
    propTab.addProp(name.code(), value);
}

std::size_t SyntaxProg::getNqubits() const {
    return nqubits;
}

std::vector<VarSymbol *> SyntaxProg::getQVars() const {
    return symTab.getQVars();
}

std::vector<VarSymbol *> SyntaxProg::getCVars() const {
    return symTab.getCVars();
}

bool SyntaxProg::hasCVars() const {
    return ncslots > 0;
}

std::size_t SyntaxProg::cStateSize() const {
    return ncslots;
}

const PropTable &SyntaxProg::getPropTab() const {
    return propTab;
}

void SyntaxProg::dump() const {
    std::cout << "Prog: " << Token::name(name) << std::endl;
    std::cout << "nQubits: " << nqubits << std::endl;
    std::cout << "nClassicalSlots: " << ncslots << std::endl;
    std::cout << "Symbol Table: " << std::endl;
    symTab.dump();
    std::cout << "Statements: " << std::endl;
    if (stmSeq != nullptr)
        stmSeq->dump();
    std::cout << "Control Flow Graph: " << std::endl;
    cfg.dump();
    std::cout << "CachedNodes: " << std::endl;
    cachedNodes.dump();
    std::cout << "Propositions: " << std::endl;
    propTab.dump();
}
