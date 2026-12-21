//
// Created by CanhDo on 2024/11/15.
//

#ifndef SYNTAXPROG_HPP
#define SYNTAXPROG_HPP

#include "PropTable.hpp"
#include "ast/CachedNode.hpp"
#include "ast/ExpNode.hpp"
#include "ast/StmSeq.hpp"
#include "core/ControlFlowGraph.hpp"
#include "core/SymbolTable.hpp"
#include "core/Token.hpp"
#include "core/type.hpp"
#include <cstddef>
#include <string>

class SyntaxProg {
public:
    SyntaxProg() = default;

    SyntaxProg(Token prog);

    ~SyntaxProg();

    static constexpr std::size_t maxCSlots = 65536;

    static constexpr std::size_t maxQubits = 65536;

    std::string addVarDecl(TokenList *variables, TypeInfo typeInfo);

    std::string addConstDecl(TokenList *constants, Type type);

    void addStmSeq(StmSeq *stmSeq);

    StmSeq *getStmSeq() const;

    const ControlFlowGraph &getCfg() const;

    int getName() const;

    bool hasVarSymbol(const Token &token);

    VarSymbol *lookupVar(const Token &token);

    bool isQVar(const Token &token);

    bool hasConstSymbol(const Token &token);

    Symbol *lookup(const Token &token);

    // Caching for expressions and for the statements that can be shared
    template <class T>
    T *makeNode(T *node) {
        return static_cast<T *>(cachedNodes.makeNode(node));
    }

    void addProp(Token name, ExpNode *value);

    // number of qubits: one per scalar and per array element
    std::size_t getNqubits() const;

    std::vector<VarSymbol *> getQVars() const;

    std::vector<VarSymbol *> getCVars() const;

    bool hasCVars() const;

    // the number of slots of the classical state: one per scalar and per array element
    std::size_t cStateSize() const;

    const PropTable &getPropTab() const;

    // for debugging
    void dump() const;

private:
    int name; // program name
    std::size_t nqubits; // number of qubits
    std::size_t ncslots; // number of classical slots
    SymbolTable symTab; // store variables and constants
    StmSeq *stmSeq; // store statements (quantum programs)
    ControlFlowGraph cfg; // control flow of the statements, built once in addStmSeq()
    CachedNode cachedNodes; // owns the shared nodes of the ASTs: expressions and shared statements
    PropTable propTab; // store propositions
};
#endif//SYNTAXPROG_HPP
