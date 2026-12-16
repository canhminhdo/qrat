/* Section 1: Declarations */
%define parse.error detailed
%{
#include <stdio.h>
#include <cstdlib>
#include <vector>
#include "lexer.hpp"
#include "parser/lexerAux.hpp"
#include "utility/Vector.hpp"
#include "utility/fileReader.hpp"
#include "core/Token.hpp"
#include "core/global.hpp"
#include "core/type.hpp"
#include "core/Search.hpp"
#include "ast/Node.hpp"
#include "ast/KetExpNode.hpp"
#include "ast/QubitExpNode.hpp"
#include "ast/ExpNode.hpp"
#include "ast/OpExpNode.hpp"
#include "ast/ConstExpNode.hpp"
#include "ast/NumExpNode.hpp"
#include "ast/StmNode.hpp"
#include "ast/StmSeq.hpp"
#include "ast/AssignStmNode.hpp"
#include "ast/AtomicStmNode.hpp"
#include "ast/CVarExpNode.hpp"
#include "ast/MeasAssignStmNode.hpp"
#include "ast/SkipStmNode.hpp"
#include "ast/UnitaryStmNode.hpp"
#include "ast/MeasExpNode.hpp"
#include "ast/CondExpNode.hpp"
#include "ast/CondStmNode.hpp"
#include "ast/WhileStmNode.hpp"
#include "ast/BoolExpNode.hpp"
#include "ast/InitExpNode.hpp"
#include "ast/PropExpNode.hpp"
#include "ast/SpanExpNode.hpp"
#include "ast/ProductKetExpNode.hpp"
#include "ast/MathConstExpNode.hpp"
#include "dd/DDOperation.hpp"

#include "Definitions.hpp"
#include <vector>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <memory>
#include <string>
#include "core/VarSymbol.hpp"
#include "utility/macros.hpp"
#include "utility/Tty.hpp"
#include "Configuration.hpp"

// for interpreter and programs
SyntaxProg *currentSyntaxProg;

// set when a ket coefficient was invalid in the enclosing span or initializer
static bool badKetCoefficient = false;

// reports a variable that is undefined or not a qubit where a qubit is required
static bool checkQVar(const Token &token);

// reports an array size that is not a positive integer and deletes it
static bool checkArraySize(NumExpNode *size);

// the error message for an initial value of a classical variable or array element, or "" if it is valid
static std::string checkCInitValue(VarSymbol *var, const std::string &name, NumExpNode *num);

// the classical variable the token names, or null after reporting that it is undefined or a qubit
static VarSymbol *checkCVar(const Token &token);

// the quotient of a rational literal a/b or null after reporting an error
static ExpNode *makeQuotient(const char *text);

// deletes the numbers of a brace list of initial values together with the list
struct InitNumberListDeleter {
    void operator()(std::vector<ExpNode *> *values) const {
        for (auto *value: *values) {
            delete value;
        }
        delete values;
    }
};

extern DeclMode declFlag;

// for lexer
void yyerror(const char *s);
int yyparse(void);
int yylex (void);
extern FILE *yyin;
extern char *yytext;
extern int yylineno;

// for loading files
extern std::vector<char *> pendingFiles;

#define EXP_NODE(node) dynamic_cast<ExpNode *>(node)
#define STM_NODE(node) dynamic_cast<StmNode *>(node)
#define ATOMIC_STM_NODE(node) dynamic_cast<AtomicStmNode *>(node)
#define NUM_EXP_NODE(node) dynamic_cast<NumExpNode *>(node)
#define PROP_EXP_NODE(node) dynamic_cast<PropExpNode *>(node)
#define CVAR_EXP_NODE(node) dynamic_cast<CVarExpNode *>(node)
#define MEAS_EXP_NODE(node) dynamic_cast<MeasExpNode *>(node)
%}

%union {
    Token yyToken;
    int codeNr; // the code of the string encoded in the string table
    Type type; // type of variables and constants
    TypeInfo typeInfo; // declared type of a variable
    GateInfo gateInfo; // type of quantum operations
    TokenList *yyTokenList;
    Node *node;
    ExpNode *expr;
    StmNode *stm;
    StmSeq *stmSeq;
    Search::Type searchType;
    qc::fp param;
    std::vector<qc::fp> *params;
    std::pair<int, int> *searchParams;
    char *str;
    std::vector<char *> *args;
    std::vector<ExpNode *> *exprList;
}

/* declare tokens */
/* for programs */
%token KW_PROG KW_IS KW_VAR KW_CONST KW_WHERE KW_INIT KW_PROP KW_BEGIN KW_END
%token KW_LOAD KW_QUIT
%token <str> FILENAME
%token KW_QUBIT KW_COMPLEX KW_BIT KW_INT
%token <yyToken> IDENTIFIER
%token KW_SKIP
%token KW_IF KW_THEN KW_ELSE KW_FI
%token KW_WHILE KW_DO KW_OD
%token KW_ASSIGN
%token KW_KET_ZERO KW_KET_ONE KW_KET_RANDOM KW_KET_PLUS KW_KET_MINUS KW_KET_PHI_PLUS KW_KET_PHI_MINUS KW_KET_PSI_PLUS KW_KET_PSI_MINUS
%token INTEGER RATIONAL REAL
%token KW_PI KW_PI_2 KW_PI_4 KW_TAU KW_E
%token <gateInfo> KW_SINGLE_TARGET_OP KW_SINGLE_TARGET_COP KW_SINGLE_TARGET_MCOP
%token <gateInfo> KW_SINGLE_TARGET_OP_WITH_ONE_PARAM KW_SINGLE_TARGET_COP_WITH_ONE_PARAM KW_SINGLE_TARGET_MCOP_WITH_ONE_PARAM
%token <gateInfo> KW_SINGLE_TARGET_OP_WITH_TWO_PARAM KW_SINGLE_TARGET_COP_WITH_TWO_PARAM KW_SINGLE_TARGET_MCOP_WITH_TWO_PARAM
%token <gateInfo> KW_SINGLE_TARGET_OP_WITH_THREE_PARAM KW_SINGLE_TARGET_COP_WITH_THREE_PARAM KW_SINGLE_TARGET_MCOP_WITH_THREE_PARAM
%token <gateInfo> KW_TWO_TARGET_OP KW_TWO_TARGET_COP KW_TWO_TARGET_MCOP
%token <gateInfo> KW_TWO_TARGET_OP_WITH_ONE_PARAM KW_TWO_TARGET_COP_WITH_ONE_PARAM KW_TWO_TARGET_MCOP_WITH_ONE_PARAM
%token <gateInfo> KW_TWO_TARGET_OP_WITH_TWO_PARAM KW_TWO_TARGET_COP_WITH_TWO_PARAM KW_TWO_TARGET_MCOP_WITH_TWO_PARAM
%token KW_MEASURE
%token KW_EQUAL KW_NE KW_LE KW_GE
/* for commands */
%token KW_PCHECK
%token <str> FORMULA_STR BASIS_STR
%token KW_SEARCH KW_PSEARCH KW_IN KW_WITH KW_SUCH KW_THAT KW_BASIS KW_PROB KW_AMP KW_OF KW_STATE
%token KW_ARROW_ONE KW_ARROW_STAR KW_ARROW_PLUS KW_ARROW_EXCLAMATION
%token KW_TRUE KW_FALSE KW_AND KW_OR KW_NOT KW_PROJ KW_SPAN
%token <str> KET_STR
%token KW_SHOW KW_PATH
%token KW_SET KW_TIMING KW_ON KW_OFF
%token KW_SEED
%token KW_BACKEND KW_MQT KW_DW
%token EOL
%token <str> KW_ARGUMENT
/* for atomic statement */
%token KW_ATOMIC

/* types for nonterminal sysmbols */
%nterm <yyToken> token varName propName
%nterm <typeInfo> typeName
%nterm <gateInfo> operation operationWithParams
%nterm <yyTokenList> varNameList
%nterm <expr> number basis bellState measure condExp property basisProp initValue signedNumber
%nterm <expr> ketExp ketTerm ketAtom scalar scalarFactor
%nterm <exprList> ketList initNumberList
%nterm <stm> stm skipStm unitaryStm condStm loopStm atomicStm assignStm
%nterm <expr> cVar cexp cOr cAnd cNot cRel cSum cProd cUnary cPrimary
%nterm <stmSeq> stmList
%nterm <searchType> arrow
%nterm <param> param
%nterm <params> params
%nterm <searchParams> searchParams
%nterm <str> filePath argument
%nterm <args> arguments
/* start symbol
%start top
*/

/* precedence and associativity */
%left '-' '+'
%left '*' '/'
%left UMINUS    /* precedence for unary minus */
%right '^'
%nonassoc '.'  /* %precedence '.' */
%left KW_OR
%left KW_AND
%left KW_NOT

/* Section 2: BNF rules and actions */
%%
top :   /* empty */
    |   top item
    ;

item    :   prog
        |   command
        ;

prog    :   KW_PROG
            token
                {
                    interpreter.setCurrentProg($2);
                    currentSyntaxProg = interpreter.getCurrentProg();
                }
            KW_IS startDecl startConst startWhere startInit startProp begin KW_END
                {
                    interpreter.finalizeProg();
                }
        |   KW_PROG token error KW_END
                {
                    if (currentSyntaxProg != nullptr) {
                        delete currentSyntaxProg;
                    }
                    yyerrok;
                    yyclearin;
                }
        ;
token   :   IDENTIFIER;

/* declaration */
startDecl   :   /* empty */
            |   KW_VAR decList
            ;

decList :   decl
        |   decList decl
        ;

decl    :   varNameList ':' typeName expectedSemi
                {
                    if (declFlag == VAR_DECL) {
                        currentSyntaxProg->addVarDecl($1, $3);
                    } else if (declFlag == CONST_DECL) {
                        if (isClassicalType($3.type)) {
                            yyerror("Classical types (bit, int) are only for variables, not constants");
                            delete $1;
                            YYERROR;
                        }
                        currentSyntaxProg->addConstDecl($1, $3.type);
                    }
                    delete $1;
                }
            ;
varNameList :   varName
                    {
                        $$ = new TokenList();
                        $$->push_back($1);
                    }
            |   varNameList ',' varName
                    {
                        $1->push_back($3);
                        $$ = $1;
                    }
            ;
varName :   IDENTIFIER ;
typeName    :   KW_QUBIT { $$ = TypeInfo{Type::Qubit, 0}; }
            |   KW_COMPLEX { $$ = TypeInfo{Type::Complex, 0}; }
            |   KW_BIT { $$ = TypeInfo{Type::Bit, 0}; }
            |   KW_INT { $$ = TypeInfo{Type::Int, 0}; }
            |   KW_BIT '[' signedNumber ']'
                    {
                        if (!checkArraySize(NUM_EXP_NODE($3))) {
                            YYERROR;
                        }
                        $$ = TypeInfo{Type::Bit, NUM_EXP_NODE($3)->getIntVal()};
                        delete $3;
                    }
            |   KW_INT '[' signedNumber ']'
                    {
                        if (!checkArraySize(NUM_EXP_NODE($3))) {
                            YYERROR;
                        }
                        $$ = TypeInfo{Type::Int, NUM_EXP_NODE($3)->getIntVal()};
                        delete $3;
                    }
            ;

/* constants */
startConst  :   /* empty */
            |   KW_CONST decList
            ;

/* constraints for constants */
startWhere  :   /* empty */
            |   KW_WHERE decList
            ;

/* atomic propositions */
startProp   :   /* empty */
            |   KW_PROP propList
            ;

propList    :   prop
            |   propList prop
            ;

prop    :   propName KW_ASSIGN property
                {
                    currentSyntaxProg->addProp($1, $3);
               }
           expectedSemi
       ;

propName    :   IDENTIFIER;

/* initialization */
startInit   :   /* empty */
            |   KW_INIT initList
            ;
initList    :   init
            |   initList init
            ;

init    :   varName KW_ASSIGN resetKetFlag initValue expectedSemi
                {
                    // a number comes from signedNumber and is not cached
                    auto *num = NUM_EXP_NODE($4);
                    if (badKetCoefficient) {
                        // already reported
                        YYERROR;
                    }
                    auto *var = currentSyntaxProg->lookupVar($1);
                    if (var == nullptr) {
                        yyerror(("Variable " + std::string($1.name()) + " is undefined").c_str());
                        delete num;
                        YYERROR;
                    }
                    if (var->isCVar()) {
                        const std::string name = $1.name();
                        std::string errMsg;
                        if (var->isArray()) {
                            errMsg = name + " is an array; initialize it with a brace list of " +
                                     std::to_string(var->getArraySize()) + " values or one element at a time";
                        } else if (num == nullptr) {
                            errMsg = name + " is " + (var->getType() == Type::Bit ? "a bit" : "an int") +
                                     "; initialize it with an integer";
                        } else {
                            errMsg = checkCInitValue(var, name, num);
                        }
                        if (!errMsg.empty()) {
                            yyerror(errMsg.c_str());
                            delete num;
                            YYERROR;
                        }
                        var->setInitValue(0, num->getIntVal());
                        delete num;
                    } else {
                        if (num != nullptr) {
                            yyerror((std::string($1.name()) + " is a qubit; initialize it with a ket or random").c_str());
                            delete num;
                            YYERROR;
                        }
                        if (auto *ket = dynamic_cast<KetExpNode *>($4); ket == nullptr || ket->getType() != KetType::KET_RANDOM) {
                            const int width = SpanExpNode::ketWidth($4);
                            if (width < 0) {
                                yyerror(("The initial value of " + std::string($1.name()) + " adds kets on different numbers of qubits").c_str());
                                YYERROR;
                            }
                            if (width != 1) {
                                yyerror(("The initial value of " + std::string($1.name()) + " is on " + std::to_string(width) +
                                         " qubits; an initializer sets one qubit").c_str());
                                YYERROR;
                            }
                        }
                        currentSyntaxProg->addInit($1, $4);
                    }
                }
        |   varName KW_ASSIGN resetKetFlag '{' initNumberList '}' expectedSemi
                {
                    // a whole classical array: one value per element
                    std::unique_ptr<std::vector<ExpNode *>, InitNumberListDeleter> values($5);
                    auto *var = currentSyntaxProg->lookupVar($1);
                    const std::string name = $1.name();
                    std::string errMsg;
                    if (var == nullptr) {
                        errMsg = "Variable " + name + " is undefined";
                    } else if (!var->isCVar()) {
                        errMsg = name + " is a qubit; initialize it with a ket or random";
                    } else if (!var->isArray()) {
                        errMsg = name + " is not an array; initialize it with one integer";
                    } else if (static_cast<int>(values->size()) != var->getArraySize()) {
                        errMsg = name + " has " + std::to_string(var->getArraySize()) + " elements but its initializer gives " +
                                 std::to_string(values->size());
                    }
                    std::vector<int> initValues;
                    for (std::size_t k = 0; errMsg.empty() && k < values->size(); k++) {
                        auto *num = NUM_EXP_NODE(values->at(k));
                        errMsg = checkCInitValue(var, name + "[" + std::to_string(k) + "]", num);
                        if (errMsg.empty()) {
                            initValues.push_back(num->getIntVal());
                        }
                    }
                    if (!errMsg.empty()) {
                        yyerror(errMsg.c_str());
                        YYERROR;
                    }
                    var->setInitValues(initValues);
                }
        |   varName '[' signedNumber ']' KW_ASSIGN signedNumber expectedSemi
                {
                    // one element of a classical array
                    std::unique_ptr<NumExpNode> index(NUM_EXP_NODE($3));
                    std::unique_ptr<NumExpNode> value(NUM_EXP_NODE($6));
                    auto *var = currentSyntaxProg->lookupVar($1);
                    const std::string name = $1.name();
                    std::string errMsg;
                    if (var == nullptr) {
                        errMsg = "Variable " + name + " is undefined";
                    } else if (!var->isCVar() || !var->isArray()) {
                        errMsg = name + " is not an array";
                    } else if (!index->isInt()) {
                        errMsg = "An array index must be an integer";
                    } else if (index->getIntVal() < 0 || index->getIntVal() >= var->getArraySize()) {
                        errMsg = "Index " + std::to_string(index->getIntVal()) + " is out of range for " + name +
                                 " (size " + std::to_string(var->getArraySize()) + ")";
                    } else {
                        errMsg = checkCInitValue(var, name + "[" + std::to_string(index->getIntVal()) + "]", value.get());
                    }
                    if (!errMsg.empty()) {
                        yyerror(errMsg.c_str());
                        YYERROR;
                    }
                    var->setInitValue(index->getIntVal(), value->getIntVal());
                }
            ;

/* clears the flag set by an invalid ket coefficient before an initial value is parsed */
resetKetFlag    :   /* empty */
                        {
                            badKetCoefficient = false;
                        }
                ;

/* a number with an optional sign where a sign is its own token */
signedNumber    :   number
                |   '-' number
                        {
                            NUM_EXP_NODE($2)->negate();
                            $$ = $2;
                        }
                |   '+' number
                        {
                            $$ = $2;
                        }
                ;

initNumberList  :   signedNumber
                        {
                            $$ = new std::vector<ExpNode *>();
                            $$->push_back($1);
                        }
                |   initNumberList ',' signedNumber
                        {
                            $1->push_back($3);
                            $$ = $1;
                        }
                ;

initValue   :   KW_KET_RANDOM
                    {
                        $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_RANDOM));
                    }
            |   ketExp
            |   signedNumber
            ;

basis   :   KW_KET_ZERO
                {
                    $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_ZERO));
                }
        |   KW_KET_ONE
                {
                    $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_ONE));
                }
        |   KW_KET_PLUS
                {
                    $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_PLUS));
                }
        |   KW_KET_MINUS
                {
                    $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_MINUS));
                }
        |   KW_KET_RANDOM
                {
                    $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_RANDOM));
                }
        ;

bellState   :   KW_KET_PHI_PLUS
                    {
                        $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_PHI_PLUS));
                    }
            |   KW_KET_PHI_MINUS
                    {
                        $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_PHI_MINUS));
                    }
            |   KW_KET_PSI_PLUS
                    {
                        $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_PSI_PLUS));
                    }
            |   KW_KET_PSI_MINUS
                    {
                        $$ = currentSyntaxProg->makeNode(new KetExpNode(KetType::KET_PSI_MINUS));
                    }
            ;

number      :   INTEGER
                    {
                        try {
                            $$ = new NumExpNode(NumType::INT, yytext);
                        } catch (const std::out_of_range &e) {
                            yyerror(e.what());
                            YYERROR;
                        }
                    }
            |   RATIONAL
                    {
                        char *slash = nullptr;
                        errno = 0;
                        const long numerator = std::strtol(yytext, &slash, 10);
                        const long denominator = std::strtol(slash + 1, nullptr, 10);
                        if (errno == ERANGE) {
                            yyerror(("Rational number " + std::string(yytext) + " is out of the 64-bit range").c_str());
                            YYERROR;
                        }
                        if (denominator == 0) {
                            yyerror("Division by zero in a rational number");
                            YYERROR;
                        }
                        $$ = new NumExpNode(numerator, denominator);
                    }
            |   REAL
                    {
                        $$ = new NumExpNode(NumType::REAL, yytext);
                    }
            ;

/* statements */
begin   :   /* empty */
        |   KW_BEGIN stmList
                {
                    currentSyntaxProg->addStmSeq($2);
                }
        ;
stmList :   stm
                {
                    $$ = new StmSeq();
                    $$->addStm($1);
                }
        |   stmList stm
                {
                    $1->addStm($2);
                    $$ = $1;
                }
        ;
stm :   skipStm
    |   unitaryStm
    |   assignStm
    |   condStm
    |   loopStm
    |   atomicStm
    ;

/* atomic statement */
atomicStm   :   KW_ATOMIC '{' stmList  '}' expectedSemi
                {
                    $$ = new AtomicStmNode($3);
                    if (!ATOMIC_STM_NODE($$)->isValid()) {
                        yyerror("Invalid atomic statement since it contains a conditional, loop or measurement statement");
                        delete $$;
                        YYERROR;
                    }
                }
            ;

/* skip statement */
skipStm :   KW_SKIP expectedSemi
                {
                    $$ = currentSyntaxProg->makeNode(new SkipStmNode());
                }
        ;

/* classical assignment x := e; or a[e] := e;, and measurement assignment x := M[q]; */
assignStm   :   cVar KW_ASSIGN cexp expectedSemi
                    {
                        $$ = currentSyntaxProg->makeNode(new AssignStmNode(CVAR_EXP_NODE($1), $3));
                    }
            |   cVar KW_ASSIGN measure expectedSemi
                    {
                        $$ = currentSyntaxProg->makeNode(new MeasAssignStmNode(CVAR_EXP_NODE($1), MEAS_EXP_NODE($3)));
                    }
            ;

/* a classical scalar x or array element a[e] */
cVar    :   varName
                {
                    auto *var = checkCVar($1);
                    if (var == nullptr) {
                        YYERROR;
                    }
                    if (var->isArray()) {
                        yyerror(("Array " + std::string($1.name()) + " needs an index").c_str());
                        YYERROR;
                    }
                    $$ = currentSyntaxProg->makeNode(new CVarExpNode(var));
                }
        |   varName '[' cexp ']'
                {
                    auto *var = checkCVar($1);
                    if (var == nullptr) {
                        YYERROR;
                    }
                    if (!var->isArray()) {
                        yyerror(("Variable " + std::string($1.name()) + " is not an array").c_str());
                        YYERROR;
                    }
                    $$ = currentSyntaxProg->makeNode(new CVarExpNode(var, $3));
                }
        ;

/* classical expression, one rule per binding level from the loosest to the tightest:
   or < and < not < comparisons < + - < * / % < unary minus */
cexp    :   cOr
        ;
cOr     :   cAnd
        |   cOr KW_OR cAnd
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::OR, $1, $3));
                }
        ;
cAnd    :   cNot
        |   cAnd KW_AND cNot
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::AND, $1, $3));
                }
        ;
cNot    :   cRel
        |   KW_NOT cNot
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::NOT, nullptr, $2));
                }
        ;
/* comparisons do not chain: a < b < c is a syntax error */
cRel    :   cSum
        |   cSum KW_EQUAL cSum
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::EQ, $1, $3));
                }
        |   cSum KW_NE cSum
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::NE, $1, $3));
                }
        |   cSum '<' cSum
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::LT, $1, $3));
                }
        |   cSum KW_LE cSum
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::LE, $1, $3));
                }
        |   cSum '>' cSum
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::GT, $1, $3));
                }
        |   cSum KW_GE cSum
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::GE, $1, $3));
                }
        ;
cSum    :   cProd
        |   cSum '+' cProd
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::ADD, $1, $3));
                }
        |   cSum '-' cProd
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::SUB, $1, $3));
                }
        ;
cProd   :   cUnary
        |   cProd '*' cUnary
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MUL, $1, $3));
                }
        |   cProd '/' cUnary
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, $1, $3));
                }
        |   cProd '%' cUnary
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MOD, $1, $3));
                }
        ;
cUnary  :   cPrimary
        |   '-' cUnary
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MINUS, nullptr, $2));
                }
        ;
cPrimary    :   INTEGER
                    {
                        try {
                            $$ = currentSyntaxProg->makeNode(new NumExpNode(NumType::INT, yytext));
                        } catch (const std::out_of_range &e) {
                            yyerror(e.what());
                            YYERROR;
                        }
                    }
            |   RATIONAL
                    {
                        $$ = makeQuotient(yytext);
                        if ($$ == nullptr) {
                            YYERROR;
                        }
                    }
            |   REAL
                    {
                        yyerror(("A classical expression takes integers only, not " + std::string(yytext)).c_str());
                        YYERROR;
                    }
            |   cVar
            |   '(' cexp ')'
                    {
                        $$ = $2;
                    }
            ;

/* unitary transformation */
unitaryStm  :   operation '[' varNameList ']' expectedSemi
                    {
                        std::string errMsg = "";
                        $$ = DDOperation::makeOperation(currentSyntaxProg, $1, $3, nullptr, errMsg);
                        delete $3;
                        if (!errMsg.empty()) {
                            yyerror(errMsg.c_str());
                            YYERROR;
                        }
                        if ($$ == nullptr) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode($$);
                    }
            |   operationWithParams '[' varNameList ']' '(' params ')' expectedSemi
                    {
                        std::string errMsg = "";
                        $$ = DDOperation::makeOperation(currentSyntaxProg, $1, $3, $6, errMsg);
                        delete $3;
                        delete $6;
                        if (!errMsg.empty()) {
                            yyerror(errMsg.c_str());
                            YYERROR;
                        }
                        if ($$ == nullptr) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode($$);
                    }
            ;
operation   :   KW_SINGLE_TARGET_OP
            |   KW_SINGLE_TARGET_COP
            |   KW_SINGLE_TARGET_MCOP
            |   KW_TWO_TARGET_OP
            |   KW_TWO_TARGET_COP
            |   KW_TWO_TARGET_MCOP
            ;

operationWithParams :   KW_SINGLE_TARGET_OP_WITH_ONE_PARAM
                    |   KW_SINGLE_TARGET_COP_WITH_ONE_PARAM
                    |   KW_SINGLE_TARGET_MCOP_WITH_ONE_PARAM
                    |   KW_TWO_TARGET_OP_WITH_ONE_PARAM
                    |   KW_TWO_TARGET_COP_WITH_ONE_PARAM
                    |   KW_SINGLE_TARGET_OP_WITH_TWO_PARAM
                    |   KW_SINGLE_TARGET_COP_WITH_TWO_PARAM
                    |   KW_SINGLE_TARGET_MCOP_WITH_TWO_PARAM
                    |   KW_TWO_TARGET_OP_WITH_TWO_PARAM
                    |   KW_TWO_TARGET_COP_WITH_TWO_PARAM
                    |   KW_TWO_TARGET_MCOP_WITH_TWO_PARAM
                    |   KW_SINGLE_TARGET_OP_WITH_THREE_PARAM
                    |   KW_SINGLE_TARGET_COP_WITH_THREE_PARAM
                    |   KW_SINGLE_TARGET_MCOP_WITH_THREE_PARAM
                    ;

params  :   param
                {
                    $$ = new std::vector<qc::fp>();
                    $$->push_back($1);
                }
        |   params ',' param
                {
                    $1->push_back($3);
                    $$ = $1;
                }
        ;
param   :   KW_PI      {   $$ = qc::PI; }
        |   KW_PI_2    {   $$ = qc::PI_2; }
        |   KW_PI_4    {   $$ = qc::PI_4; }
        |   KW_TAU     {   $$ = qc::TAU; }
        |   KW_E       {   $$ = qc::E; }
        |   signedNumber
                {
                    if (NUM_EXP_NODE($1)->isInt()) {
                        $$ = NUM_EXP_NODE($1)->getIntVal();
                    } else {
                        $$ = NUM_EXP_NODE($1)->getFloatVal();
                    }
                    delete $1;
                }
        ;

/* conditional statement */
condStm :   KW_IF condExp KW_THEN stmList KW_ELSE stmList KW_FI expectedSemi
                {
                    $$ = new CondStmNode($2, $4, $6);
                }
        ;
/* loop statement */
loopStm :   KW_WHILE condExp KW_DO stmList KW_OD expectedSemi
                {
                    $$ = new WhileStmNode($2, $4);
                }
        ;

/* measurement */
measure :   KW_MEASURE '[' varName ']'
                {
                    if (!checkQVar($3)) {
                        YYERROR;
                    }
                    $$ = currentSyntaxProg->makeNode(new MeasExpNode(currentSyntaxProg->lookup($3)));
                }
        ;
/* conditional expression */
condExp :   measure KW_EQUAL signedNumber
                {
                    $3 = currentSyntaxProg->makeNode($3);
                    $$ = currentSyntaxProg->makeNode(new CondExpNode($1, RelOpType::EQ, $3));
                    if (!NUM_EXP_NODE($3)->isZeroOrOne()) {
                        yyerror("The measurement result must be 0 or 1");
                        YYERROR;
                    }
                }
        |   signedNumber KW_EQUAL measure
                {
                    $1 = currentSyntaxProg->makeNode($1);
                    $$ = currentSyntaxProg->makeNode(new CondExpNode($3, RelOpType::EQ, $1));
                    if (!NUM_EXP_NODE($1)->isZeroOrOne()) {
                        yyerror("The measurement result must be 0 or 1");
                        YYERROR;
                    }
                }
        ;

/* expected semicolon */
expectedSemi    :   ';';

/* expected dot */
expectedDot :   '.';

/* commands */
command :   loadFile
        |   pcheck
        |   search
        |   psearch
        |   showPath
        |   showState
        |   showBasisProb
        |   showBasisAmp
        |   setParam
        |   quit
        ;

/* load file */
loadFile    :   KW_LOAD filePath expectedDot
                    {
                        // printFile($2);
                        if (!(yyin = fopen($2, "r"))) {
                            yyerror(("Opening file '" + std::string($2) + "': " + strerror(errno)).c_str());
                            free($2);
                            YYERROR;
                        }
                        fclose(yyin);
                        pendingFiles.push_back($2);
                    }
            ;

filePath    :   FILENAME
            ;

/* set showing time, random seed, and simulation backend */
setParam    :   setShowingTime
            |   setRandomSeed
            |   setBackend
            ;

setShowingTime  :   KW_SET KW_SHOW KW_TIMING KW_ON expectedDot
                        {
                            Configuration::showTiming = true;
                            std::cout << "Show timing is on." << std::endl;
                        }
                |   KW_SET KW_SHOW KW_TIMING KW_OFF expectedDot
                        {
                            Configuration::showTiming = false;
                            std::cout << "Show timing is off." << std::endl;
                        }
                ;

setRandomSeed   :   KW_SET KW_KET_RANDOM KW_SEED signedNumber expectedDot
                        {
                            if (!NUM_EXP_NODE($4)->isInt()) {
                                yyerror("The seed must be an integer");
                                YYERROR;
                            }
                            Configuration::seed = NUM_EXP_NODE($4)->getIntVal();

                            delete $4;
                            std::cout << "Random seed is set to "<< Configuration::seed << "." << std::endl;
                        }
                ;

setBackend  :   KW_SET KW_BACKEND KW_MQT expectedDot
                    {
                        Configuration::backend = Configuration::SimBackend::MQT;
                        std::cout << "Simulation backend is set to mqt." << std::endl;
                    }
            |   KW_SET KW_BACKEND KW_DW expectedDot
                    {
                        Configuration::backend = Configuration::SimBackend::EXACT;
                        std::cout << "Simulation backend is set to exact." << std::endl;
                    }
            ;

/* pcheck command */
pcheck  :   KW_PCHECK KW_IN token
                {
                    if (!interpreter.existProg($3)) {
                        yyerror(("PCheck in an undefined program: " + std::string($3.name())).c_str());
                        YYERROR;
                    }
                    currentSyntaxProg = interpreter.getCurrentProg();
                }
            KW_WITH
            FORMULA_STR
            arguments
            expectedDot
                {
                    interpreter.initializePCheck($3.code(), $6, $7);
                    interpreter.executePCheck();
                }
        ;

arguments   :   /* empty */
                {
                    $$ = new std::vector<char *>();
                }
            |   arguments argument
                {
                    $1->push_back($2);
                    $$ = $1;
                }
            ;

argument    :   KW_ARGUMENT;

/* psearch command */
psearch :   KW_PSEARCH searchParams KW_IN
            token
                {
                    if (!interpreter.existProg($4)) {
                        yyerror(("Search in an undefined program: " + std::string($4.name())).c_str());
                        YYERROR;
                    }
                    currentSyntaxProg = interpreter.getCurrentProg();
                }
            KW_WITH
            arrow
            KW_SUCH KW_THAT
            property
            expectedDot
                {
                    interpreter.initializeSearch($4.code(), $10, $7, $2->first, $2->second, true);
                    interpreter.execute();
                    delete $2;
                }
        |   KW_PSEARCH error expectedDot
                {
                    yyerrok;
                    yyclearin;
                }
        ;

/* search command */
search  :   KW_SEARCH searchParams KW_IN
            token
                {
                    if (!interpreter.existProg($4)) {
                        yyerror(("Search in an undefined program: " + std::string($4.name())).c_str());
                        YYERROR;
                    }
                    currentSyntaxProg = interpreter.getCurrentProg();
                }
            KW_WITH
            arrow
            KW_SUCH KW_THAT
            property
            expectedDot
                {
                    interpreter.initializeSearch($4.code(), $10, $7, $2->first, $2->second);
                    interpreter.execute();
                    delete $2;
                }
        |   KW_SEARCH error expectedDot
                {
                    yyerrok;
                    yyclearin;
                }
        ;

searchParams    :   /* empty */
                        {
                            $$ = new std::pair<int, int>(UNBOUNDED, UNBOUNDED);
                        }
                |   '[' signedNumber ']'
                        {
                            if (!NUM_EXP_NODE($2)->isInt()) {
                                yyerror("The number of solutions must be an integer");
                                delete $2;
                                YYERROR;
                            }
                            $$ = new std::pair<int, int>(NUM_EXP_NODE($2)->getIntVal(), UNBOUNDED);
                            delete $2;
                        }
                |   '[' ',' signedNumber ']'
                        {
                            if (!NUM_EXP_NODE($3)->isInt()) {
                                yyerror("The bounded depth must be an integer");
                                YYERROR;
                            }
                            $$ = new std::pair<int, int>(UNBOUNDED, NUM_EXP_NODE($3)->getIntVal());
                            delete $3;
                        }
                |   '[' signedNumber ',' signedNumber ']'
                        {
                            if (!NUM_EXP_NODE($2)->isInt()) {
                                yyerror("The number of solutions must be an integer");
                                YYERROR;
                            }
                            if (!NUM_EXP_NODE($4)->isInt()) {
                                yyerror("The bounded depth must be an integer");
                                YYERROR;
                            }
                            $$ = new std::pair<int, int>(NUM_EXP_NODE($2)->getIntVal(), NUM_EXP_NODE($4)->getIntVal());
                            delete $2;
                            delete $4;
                        }
                ;

arrow   :   KW_ARROW_ONE
                {
                    $$ = Search::Type::ARROW_ONE;
                }
        |   KW_ARROW_STAR
                {
                    $$ = Search::Type::ARROW_STAR;
                }
        |   KW_ARROW_PLUS
                {
                    $$ = Search::Type::ARROW_PLUS;
                }
        |   KW_ARROW_EXCLAMATION
                {
                    $$ = Search::Type::ARROW_EXCLAMATION;
                }
        ;

property    :   '(' property ')'
                    {
                        $$ = $2;
                    }
            |   KW_TRUE
                    {
                        $$ = currentSyntaxProg->makeNode(new BoolExpNode(BoolType::TRUE));
                    }
            |   KW_FALSE
                    {
                        $$ = currentSyntaxProg->makeNode(new BoolExpNode(BoolType::FALSE));
                    }
            |   KW_PROJ '(' varName ',' basisProp ')'
                    {
                        if (!checkQVar($3)) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new PropExpNode(currentSyntaxProg->lookup($3), $5));
                    }
            |   KW_PROJ '(' varName ',' varName ',' bellState ')'
                    {
                        if (!checkQVar($3) || !checkQVar($5)) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new PropExpNode(currentSyntaxProg->lookup($3), currentSyntaxProg->lookup($5), $7));
                    }
            |   KW_SPAN
                    {
                        badKetCoefficient = false;
                    }
                '[' varNameList ']' '{' ketList '}'
                    {
                        std::vector<Symbol *> vars;
                        std::string errMsg;
                        for (const auto &var: *$4) {
                            if (!currentSyntaxProg->hasVarSymbol(var)) {
                                errMsg = "Variable " + std::string(var.name()) + " is undefined";
                                break;
                            }
                            if (!currentSyntaxProg->isQVar(var)) {
                                errMsg = "Variable " + std::string(var.name()) + " is not a qubit";
                                break;
                            }
                            auto *symbol = currentSyntaxProg->lookup(var);
                            if (std::find(vars.begin(), vars.end(), symbol) != vars.end()) {
                                errMsg = "Variable " + std::string(var.name()) + " is listed twice in a span";
                                break;
                            }
                            vars.push_back(symbol);
                        }
                        for (std::size_t i = 0; errMsg.empty() && i < $7->size(); i++) {
                            const int width = SpanExpNode::ketWidth($7->at(i));
                            if (width < 0) {
                                errMsg = "Ket " + std::to_string(i + 1) + " of a span adds kets on different numbers of qubits";
                            } else if (static_cast<std::size_t>(width) != vars.size()) {
                                errMsg = "Ket " + std::to_string(i + 1) + " of a span is on " + std::to_string(width) +
                                         " qubit(s) but the span lists " + std::to_string(vars.size());
                            }
                        }
                        std::vector<ExpNode *> kets = *$7;
                        delete $4;
                        delete $7;
                        if (badKetCoefficient) {
                            // already reported
                            YYERROR;
                        }
                        if (!errMsg.empty()) {
                            yyerror(errMsg.c_str());
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new SpanExpNode(vars, kets));
                    }
            |   property KW_AND property
                    {
                        $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::AND, $1, $3));
                    }
            |   property KW_OR property
                    {
                        $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::OR, $1, $3));
                    }
            |   KW_NOT property %prec KW_NOT
                    {
                        $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::NOT, nullptr, $2));
                    }
            ;

/* kets of a span: linear combinations of product kets */
ketList :   ketExp
                {
                    $$ = new std::vector<ExpNode *>();
                    $$->push_back($1);
                }
        |   ketList ',' ketExp
                {
                    $1->push_back($3);
                    $$ = $1;
                }
        ;

ketExp  :   ketTerm
        |   ketExp '+' ketTerm
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::ADD, $1, $3));
                }
        |   ketExp '-' ketTerm
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::SUB, $1, $3));
                }
        |   '-' ketTerm
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MINUS, nullptr, $2));
                }
        ;

ketTerm :   ketAtom
        |   '(' ketExp ')'
                {
                    $$ = $2;
                }
        |   scalarFactor '.' ketAtom
                {
                    $$ = currentSyntaxProg->makeNode(new QubitExpNode($1, $3));
                }
        |   scalarFactor '.' '(' ketExp ')'
                {
                    $$ = currentSyntaxProg->makeNode(new QubitExpNode($1, $4));
                }
        ;

ketAtom :   KET_STR
                {
                    $$ = currentSyntaxProg->makeNode(new ProductKetExpNode($1));
                    free($1);
                }
        |   KW_KET_ZERO     { $$ = currentSyntaxProg->makeNode(new ProductKetExpNode("0")); }
        |   KW_KET_ONE      { $$ = currentSyntaxProg->makeNode(new ProductKetExpNode("1")); }
        |   KW_KET_PLUS     { $$ = currentSyntaxProg->makeNode(new ProductKetExpNode("+")); }
        |   KW_KET_MINUS    { $$ = currentSyntaxProg->makeNode(new ProductKetExpNode("-")); }
        |   bellState
        ;

/* coefficients of kets: exact in the dw backend unless a decimal is used */
scalar  :   scalarFactor
        |   scalar '+' scalar
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::ADD, $1, $3));
                }
        |   scalar '-' scalar
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::SUB, $1, $3));
                }
        |   scalar '*' scalar
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MUL, $1, $3));
                }
        |   scalar '/' scalar
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, $1, $3));
                }
        |   '-' scalar  %prec UMINUS
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MINUS, nullptr, $2));
                }
        ;

scalarFactor    :   number
                        {
                            $$ = currentSyntaxProg->makeNode($1);
                        }
                |   IDENTIFIER
                        {
                            MathConstType type;
                            if (MathConstExpNode::fromName($1.name(), type)) {
                                $$ = currentSyntaxProg->makeNode(new MathConstExpNode(type));
                            } else {
                                yyerror(("Unknown coefficient " + std::string($1.name()) + " (use i, omega or sqrt2)").c_str());
                                badKetCoefficient = true;
                                $$ = currentSyntaxProg->makeNode(new NumExpNode(0, 1));
                            }
                        }
                |   '(' scalar ')'
                        {
                            $$ = $2;
                        }
                ;

basisProp   :   basis
            |   KW_INIT '[' varName ']'
                    {
                        if (!checkQVar($3)) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new InitExpNode(currentSyntaxProg->lookup($3)));
                    }
            ;

showPath    :   KW_SHOW KW_PATH signedNumber expectedDot
                    {
                        if (!NUM_EXP_NODE($3)->isInt() || NUM_EXP_NODE($3)->getIntVal() < 0) {
                            yyerror("State ID must be a natural number for showing the path");
                            YYERROR;
                        }
                        interpreter.showPath(NUM_EXP_NODE($3)->getIntVal());
                        delete $3;
                    }
            |   KW_SHOW KW_PATH error expectedDot
                     {
                         yyerrok;
                         yyclearin;
                     }
            ;

showState   :   KW_SHOW KW_STATE signedNumber expectedDot
                    {
                        if (!NUM_EXP_NODE($3)->isInt() || NUM_EXP_NODE($3)->getIntVal() < 0) {
                            yyerror("State ID must be a natural number for showing the state");
                            YYERROR;
                        }
                        interpreter.showState(NUM_EXP_NODE($3)->getIntVal());
                        delete $3;
                    }
            |   KW_SHOW KW_STATE error expectedDot
                     {
                         yyerrok;
                         yyclearin;
                     }
            ;

showBasisProb   :   KW_SHOW KW_PROB KW_OF KW_BASIS BASIS_STR KW_IN KW_STATE signedNumber expectedDot
                        {
                            if (!NUM_EXP_NODE($8)->isInt() || NUM_EXP_NODE($8)->getIntVal() < 0) {
                                yyerror("State ID must be a natural number for showing the state");
                                YYERROR;
                            }
                            if (interpreter.getCurrentProg()->getNqubits() != strlen($5)) {
                                yyerror("The length of the basis string does not match the number of qubits");
                                YYERROR;
                            }
                            interpreter.showBasisInfo(NUM_EXP_NODE($8)->getIntVal(), $5);
                            free($5);
                            delete $8;
                        }
                |   KW_SHOW KW_PROB KW_OF KW_BASIS error expectedDot
                         {
                             yyerrok;
                             yyclearin;
                         }
                ;

showBasisAmp   :   KW_SHOW KW_AMP KW_OF KW_BASIS BASIS_STR KW_IN KW_STATE signedNumber expectedDot
                        {
                            if (!NUM_EXP_NODE($8)->isInt() || NUM_EXP_NODE($8)->getIntVal() < 0) {
                                yyerror("State ID must be a natural number for showing the state");
                                YYERROR;
                            }
                            if (interpreter.getCurrentProg()->getNqubits() != strlen($5)) {
                                yyerror("The length of the basis string does not match the number of qubits");
                                YYERROR;
                            }
                            interpreter.showBasisInfo(NUM_EXP_NODE($8)->getIntVal(), $5, false);
                            free($5);
                            delete $8;
                        }
                |   KW_SHOW KW_AMP KW_OF KW_BASIS error expectedDot
                         {
                             yyerrok;
                             yyclearin;
                         }
                ;

quit    :   KW_QUIT expectedOrNotDot
                {
                    std::cout << "Bye." << std::endl;
                    exit(0);
                }
        ;

expectedOrNotDot    :   /* empty */
                    |   expectedDot
                    ;
%%

/* Section 3: C code */
#if false
int main(int argc, char **argv)
{
    // reading from a file for testing
    const char* fileName = "prog.qw";
    if (!(yyin = fopen(fileName, "r"))) {
        fprintf(stderr, "Error opening file '%s': %s\n", fileName, strerror(errno));
        return 1;
    }
    yyparse();
    fclose(yyin);

    #if false
    // test vector implementation
    Vector<int> v{5};
    v.dump();
    printf("Code: %d\n", Token::code("TELEPORT"));
    printf("Code: %d\n", Token::code("q1"));
    printf("Code: %d\n", Token::code("q2"));
    printf("Code: %d\n", Token::code("q3"));
    printf("Code: %d\n", Token::code("a"));
    printf("Code: %d\n", Token::code("b"));
    printf("Code: %d\n", Token::code("c"));
    Token::dump();
    currentSyntaxProg->dump();
    interpreter.execute();
    #endif
}
#endif

void yyerror(const char *s)
{
    if (Configuration::systemMode == LOADING_FILE_MODE) {
        std::cout << Tty(Tty::RED) << "Error: " << s << " at line " << yylineno << Tty(Tty::RESET) << std::endl;
    } else {
        std::cout << Tty(Tty::RED) << "Error: " << s << Tty(Tty::RESET) << std::endl;
    }
}

static bool checkQVar(const Token &token)
{
    if (!currentSyntaxProg->hasVarSymbol(token)) {
        yyerror(("Variable " + std::string(token.name()) + " is undefined").c_str());
        return false;
    }
    if (!currentSyntaxProg->isQVar(token)) {
        yyerror(("Variable " + std::string(token.name()) + " is not a qubit").c_str());
        return false;
    }
    return true;
}

static bool checkArraySize(NumExpNode *size)
{
    std::string errMsg;
    if (!size->isInt()) {
        errMsg = "The size of an array must be an integer";
    } else if (size->getIntVal() < 1) {
        errMsg = "An array must have at least one element";
    }
    if (!errMsg.empty()) {
        yyerror(errMsg.c_str());
        delete size;
        return false;
    }
    return true;
}

static std::string checkCInitValue(VarSymbol *var, const std::string &name, NumExpNode *num)
{
    if (!num->isInt()) {
        return "The initial value of " + name + " must be an integer";
    }
    if (var->getType() == Type::Bit && !num->isZeroOrOne()) {
        return "A bit takes 0 or 1, but " + name + " is initialized to " + std::to_string(num->getIntVal());
    }
    return "";
}

static VarSymbol *checkCVar(const Token &token)
{
    auto *var = currentSyntaxProg->lookupVar(token);
    if (var == nullptr) {
        yyerror(("Variable " + std::string(token.name()) + " is undefined").c_str());
        return nullptr;
    }
    if (!var->isCVar()) {
        yyerror(("Variable " + std::string(token.name()) + " is not a classical variable").c_str());
        return nullptr;
    }
    return var;
}

static ExpNode *makeQuotient(const char *text)
{
    const char *slash = std::strchr(text, '/');
    const std::string numerator(text, slash);
    const std::string denominator(slash + 1);
    try {
        auto *dividend = currentSyntaxProg->makeNode(new NumExpNode(NumType::INT, numerator.c_str()));
        auto *divisor = currentSyntaxProg->makeNode(new NumExpNode(NumType::INT, denominator.c_str()));
        if (divisor->isZero()) {
            yyerror("Division by zero in a rational number");
            return nullptr;
        }
        return currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, dividend, divisor));
    } catch (const std::out_of_range &e) {
        yyerror(e.what());
        return nullptr;
    }
}
