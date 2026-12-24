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
#include "ast/QVarExpNode.hpp"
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
#include "ast/BreakStmNode.hpp"
#include "ast/ContinueStmNode.hpp"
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

#include "ir/Definitions.hpp"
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

// the qubit q or array element q[e], or null after reporting an error; a literal index (with minus signs) is checked
// against the array size and stored as one integer node, so that equal elements are one node
static QVarExpNode *makeQVar(const Token &token, ExpNode *index);

// the error message for a qubit of a property whose index is not a number
static std::string constIndexError(QVarExpNode *ref);

// reports a qubit of a property whose index is not a number
static bool checkConstQVar(ExpNode *qVar);

// the name of a qubit with a constant index, as in q or q[2]
static std::string constQVarName(ExpNode *qVar);

// the error message for an initial value of a qubit or qubit array element, or "" if it is valid
static std::string checkQInitValue(const std::string &name, ExpNode *value);

// reports an array size that is not a positive integer and deletes it
static bool checkArraySize(NumExpNode *size);

// whether a number is a valid state ID
static bool isStateId(NumExpNode *num);

// the error message for an initial value of a classical variable or array element, or "" if it is valid
static std::string checkCInitValue(VarSymbol *var, const std::string &name, NumExpNode *num);

// the classical variable the token names, or null after reporting that it is undefined or a qubit
static VarSymbol *checkCVar(const Token &token);

// the numerator and denominator of a rational literal a/b in a classical expression, or null after reporting an error
static std::pair<ExpNode *, ExpNode *> *makeRatio(const char *text);

// how many loops were already open when the innermost atomic block began
static int loopDepth = 0;
static int atomicLoopBase = 0;

// reports a break or continue outside a loop, or one that leaves its atomic block for a loop outside it
static bool checkLoopJump(const char *keyword);

// the keyword of a break or continue statement, or null for any other statement
static const char *loopJumpName(StmNode *stm);

// deletes the numbers of a brace list of initial values together with the list
struct InitValueListDeleter {
    void operator()(std::vector<ExpNode *> *values) const {
        for (auto *value: *values) {
            delete dynamic_cast<NumExpNode *>(value);
        }
        delete values;
    }
};

extern DeclMode declFlag;

// for lexer
void yyerror(const char *s);
// reports an error at a given line instead of the current one (yylineno)
static void yyerrorAt(const char *s, int line);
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
    std::pair<ExpNode *, ExpNode *> *ratio; // numerator and denominator of a rational literal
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
%token KW_BREAK KW_CONTINUE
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
%token KW_RUN
%token <str> FORMULA_STR BASIS_STR
%token KW_SEARCH KW_PSEARCH KW_IN KW_WITH KW_SUCH KW_THAT KW_BASIS KW_PROB KW_AMP KW_OF KW_STATE
%token KW_ARROW_ONE KW_ARROW_STAR KW_ARROW_PLUS KW_ARROW_EXCLAMATION
%token KW_TRUE KW_FALSE KW_AND KW_OR KW_NOT KW_SPAN
%token <gateInfo> KW_PROJ
%token <str> KET_STR
%token KW_SHOW KW_PATH
%token KW_SET KW_TIMING KW_ON KW_OFF
%token KW_SEED
%token KW_BACKEND KW_MQT KW_DW
%token KW_LOOP KW_CHECK
%token EOL
%token <str> KW_ARGUMENT
/* for atomic statement */
%token KW_ATOMIC

/* types for nonterminal sysmbols */
%nterm <yyToken> token varName propName
%nterm <typeInfo> typeName
%nterm <gateInfo> operation operationWithParams
%destructor { delete $$; } qVarList params
%nterm <yyTokenList> varNameList
%nterm <expr> number basis bellState measure condExp property basisProp initValue signedNumber qVar
%nterm <expr> ketExp signedKetTerm ketTerm ketAtom scalar scalarFactor
%nterm <exprList> ketList initValueList qVarList
%nterm <stm> stm skipStm unitaryStm condStm loopStm atomicStm assignStm measStm breakStm continueStm
%nterm <expr> cVar cexp cOr cAnd cNot cRel cSum cProd cUnary cPrimary
%nterm <ratio> ratUnary
%nterm <stmSeq> stmList optStmList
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
        |   error expectedDot
                {
                    yyerrok;
                }
        ;

prog    :   KW_PROG
            token
                {
                    interpreter.setCurrentProg($2);
                    currentSyntaxProg = interpreter.getCurrentProg();
                    loopDepth = 0;
                    atomicLoopBase = 0;
                }
            KW_IS startDecl startConst startWhere startInit startProp begin KW_END
                {
                    interpreter.finalizeProg();
                }
        |   KW_PROG token error KW_END
                {
                    interpreter.discardCurrentProg();
                    currentSyntaxProg = nullptr;
                    yyerrok;
                    yyclearin;
                }
        |   KW_PROG error KW_END
                {
                    yyerrok;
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
                    std::string errMsg;
                    if (declFlag == VAR_DECL) {
                        errMsg = currentSyntaxProg->addVarDecl($1, $3);
                    } else if (declFlag == CONST_DECL) {
                        if (isClassicalType($3.type)) {
                            errMsg = "Classical types (bit, int) are only for variables, not constants";
                        } else if ($3.size > 0) {
                            errMsg = "Arrays are only for variables, not constants";
                        } else {
                            errMsg = currentSyntaxProg->addConstDecl($1, $3.type);
                        }
                    }
                    delete $1;
                    if (!errMsg.empty()) {
                        yyerror(errMsg.c_str());
                        YYERROR;
                    }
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
            |   KW_QUBIT '[' signedNumber ']'
                    {
                        if (!checkArraySize(NUM_EXP_NODE($3))) {
                            YYERROR;
                        }
                        $$ = TypeInfo{Type::Qubit, NUM_EXP_NODE($3)->getIntVal()};
                        delete $3;
                    }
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
                        const std::string name = $1.name();
                        std::string errMsg;
                        if (var->isArray()) {
                            errMsg = name + " is an array; initialize it with a brace list of " +
                                     std::to_string(var->getArraySize()) + " kets or one element at a time";
                        } else {
                            errMsg = checkQInitValue(name, $4);
                        }
                        if (!errMsg.empty()) {
                            yyerror(errMsg.c_str());
                            delete num;
                            YYERROR;
                        }
                        var->setQInitValue(0, $4);
                    }
                }
        |   varName KW_ASSIGN resetKetFlag '{' initValueList '}' expectedSemi
                {
                    // a whole array: one value per element
                    std::unique_ptr<std::vector<ExpNode *>, InitValueListDeleter> values($5);
                    if (badKetCoefficient) {
                        // already reported
                        YYERROR;
                    }
                    auto *var = currentSyntaxProg->lookupVar($1);
                    const std::string name = $1.name();
                    std::string errMsg;
                    if (var == nullptr) {
                        errMsg = "Variable " + name + " is undefined";
                    } else if (!var->isArray()) {
                        errMsg = var->isCVar() ? name + " is not an array; initialize it with one integer"
                                               : name + " is a qubit; initialize it with a ket or random";
                    } else if (static_cast<int>(values->size()) != var->getArraySize()) {
                        errMsg = name + " has " + std::to_string(var->getArraySize()) + " elements but its initializer gives " +
                                 std::to_string(values->size());
                    }
                    std::vector<int> initValues;
                    for (std::size_t k = 0; errMsg.empty() && k < values->size(); k++) {
                        const std::string element = name + "[" + std::to_string(k) + "]";
                        if (var->isQVar()) {
                            errMsg = checkQInitValue(element, values->at(k));
                            continue;
                        }
                        auto *num = NUM_EXP_NODE(values->at(k));
                        if (num == nullptr) {
                            errMsg = element + " is " + (var->getType() == Type::Bit ? "a bit" : "an int") +
                                     "; initialize it with an integer";
                        } else {
                            errMsg = checkCInitValue(var, element, num);
                        }
                        if (errMsg.empty()) {
                            initValues.push_back(num->getIntVal());
                        }
                    }
                    if (!errMsg.empty()) {
                        yyerror(errMsg.c_str());
                        YYERROR;
                    }
                    if (var->isQVar()) {
                        for (std::size_t k = 0; k < values->size(); k++) {
                            var->setQInitValue(static_cast<int>(k), values->at(k));
                        }
                    } else {
                        var->setInitValues(initValues);
                    }
                }
        |   varName '[' signedNumber ']' KW_ASSIGN resetKetFlag initValue expectedSemi
                {
                    // one element of an array
                    std::unique_ptr<NumExpNode> index(NUM_EXP_NODE($3));
                    // a number comes from signedNumber and is not cached; a ket is cached
                    std::unique_ptr<NumExpNode> number(NUM_EXP_NODE($7));
                    if (badKetCoefficient) {
                        // already reported
                        YYERROR;
                    }
                    auto *var = currentSyntaxProg->lookupVar($1);
                    const std::string name = $1.name();
                    std::string errMsg;
                    if (var == nullptr) {
                        errMsg = "Variable " + name + " is undefined";
                    } else if (!var->isArray()) {
                        errMsg = name + " is not an array";
                    } else if (!index->isInt()) {
                        errMsg = "An array index must be an integer";
                    } else if (index->getIntVal() < 0 || index->getIntVal() >= var->getArraySize()) {
                        errMsg = "Index " + std::to_string(index->getIntVal()) + " is out of range for " + name +
                                 " (size " + std::to_string(var->getArraySize()) + ")";
                    } else {
                        const std::string element = name + "[" + std::to_string(index->getIntVal()) + "]";
                        if (var->isQVar()) {
                            errMsg = checkQInitValue(element, $7);
                        } else if (number == nullptr) {
                            errMsg = element + " is " + (var->getType() == Type::Bit ? "a bit" : "an int") +
                                     "; initialize it with an integer";
                        } else {
                            errMsg = checkCInitValue(var, element, number.get());
                        }
                    }
                    if (!errMsg.empty()) {
                        yyerror(errMsg.c_str());
                        YYERROR;
                    }
                    if (var->isQVar()) {
                        var->setQInitValue(index->getIntVal(), $7);
                    } else {
                        var->setInitValue(index->getIntVal(), number->getIntVal());
                    }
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

/* the values of a brace list: integers for a classical array, kets or random for a qubit array */
initValueList   :   initValue
                        {
                            $$ = new std::vector<ExpNode *>();
                            $$->push_back($1);
                        }
                |   initValueList ',' initValue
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
        |   stmList
                {
                    $<codeNr>$ = yylineno;
                }
            stm
                {
                    if (const char *name = loopJumpName($1->getStms().back()); name != nullptr) {
                        yyerrorAt(("The statement after " + std::string(name) + " is never executed").c_str(), $<codeNr>2);
                        if (!$3->isShared()) {
                            delete $3;
                        }
                        delete $1;
                        YYERROR;
                    }
                    $1->addStm($3);
                    $$ = $1;
                }
        ;
/* a statement list that may be empty in the branches of an if */
optStmList  :   /* empty */
                    {
                        $$ = new StmSeq();
                    }
            |   stmList
            ;
stm :   skipStm
    |   unitaryStm
    |   assignStm
    |   measStm
    |   condStm
    |   loopStm
    |   breakStm
    |   continueStm
    |   atomicStm
    ;

/* atomic statement */
atomicStm   :   KW_ATOMIC '{'
                    {
                        // a break or continue in the block can only reach the loops opened inside it
                        $<codeNr>$ = atomicLoopBase;
                        atomicLoopBase = loopDepth;
                    }
                stmList  '}' expectedSemi
                {
                    atomicLoopBase = $<codeNr>3;
                    $$ = new AtomicStmNode($4);
                    if (!ATOMIC_STM_NODE($$)->isValid()) {
                        yyerror("Invalid atomic statement since it contains a measurement or an atomic statement");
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

/* measurement M[q] without a target */
measStm :   measure expectedSemi
                {
                    $$ = currentSyntaxProg->makeNode(new MeasAssignStmNode(nullptr, MEAS_EXP_NODE($1)));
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
        |   varName '['
                {
                    // An unrecognized gate name also reaches this rule.
                    if (!currentSyntaxProg->hasVarSymbol($1)) {
                        yyerror(("Unknown gate or array " + std::string($1.name())).c_str());
                        YYERROR;
                    }
                }
            cexp ']'
                {
                    auto *var = checkCVar($1);
                    if (var == nullptr) {
                        YYERROR;
                    }
                    if (!var->isArray()) {
                        yyerror(("Variable " + std::string($1.name()) + " is not an array").c_str());
                        YYERROR;
                    }
                    $$ = currentSyntaxProg->makeNode(new CVarExpNode(var, $4));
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
/* a rational literal a/b (ratUnary) is the division a / b, grouped as if its tokens were written apart:
   x * a/b is (x * a) / b, not x * (a / b) */
cProd   :   cUnary
        |   ratUnary
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, $1->first, $1->second));
                    delete $1;
                }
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
        |   cProd '*' ratUnary
                {
                    auto *product = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MUL, $1, $3->first));
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, product, $3->second));
                    delete $3;
                }
        |   cProd '/' ratUnary
                {
                    auto *quotient = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, $1, $3->first));
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, quotient, $3->second));
                    delete $3;
                }
        |   cProd '%' ratUnary
                {
                    auto *remainder = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MOD, $1, $3->first));
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::DIV, remainder, $3->second));
                    delete $3;
                }
        ;
/* a rational literal with the minus signs before it, which apply to its numerator */
ratUnary    :   RATIONAL
                    {
                        $$ = makeRatio(yytext);
                        if ($$ == nullptr) {
                            YYERROR;
                        }
                    }
            |   '-' ratUnary
                    {
                        $2->first = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MINUS, nullptr, $2->first));
                        $$ = $2;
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
unitaryStm  :   operation '[' qVarList ']' expectedSemi
                    {
                        std::string errMsg = "";
                        $$ = DDOperation::makeOperation($1, *$3, {}, errMsg);
                        delete $3;
                        if ($$ == nullptr) {
                            yyerror(errMsg.c_str());
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode($$);
                    }
            |   operationWithParams '[' qVarList ']' '(' params ')' expectedSemi
                    {
                        std::string errMsg = "";
                        $$ = DDOperation::makeOperation($1, *$3, *$6, errMsg);
                        delete $3;
                        delete $6;
                        if ($$ == nullptr) {
                            yyerror(errMsg.c_str());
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
                    |   KW_TWO_TARGET_MCOP_WITH_ONE_PARAM
                    |   KW_SINGLE_TARGET_OP_WITH_TWO_PARAM
                    |   KW_SINGLE_TARGET_COP_WITH_TWO_PARAM
                    |   KW_SINGLE_TARGET_MCOP_WITH_TWO_PARAM
                    |   KW_TWO_TARGET_OP_WITH_TWO_PARAM
                    |   KW_TWO_TARGET_COP_WITH_TWO_PARAM
                    |   KW_TWO_TARGET_MCOP_WITH_TWO_PARAM
                    |   KW_SINGLE_TARGET_OP_WITH_THREE_PARAM
                    |   KW_SINGLE_TARGET_COP_WITH_THREE_PARAM
                    |   KW_SINGLE_TARGET_MCOP_WITH_THREE_PARAM
                    |   KW_PROJ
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
condStm :   KW_IF condExp KW_THEN optStmList KW_ELSE optStmList KW_FI expectedSemi
                {
                    $$ = new CondStmNode($2, $4, $6);
                }
        |   KW_IF condExp KW_THEN optStmList KW_FI expectedSemi
                {
                    // no else branch: when the guard fails, the program continues after the if
                    $$ = new CondStmNode($2, $4, new StmSeq());
                }
        ;
/* loop statement */
loopStm :   KW_WHILE condExp KW_DO
                {
                    ++loopDepth;
                    $<codeNr>$ = yylineno;
                }
            optStmList KW_OD expectedSemi
                {
                    --loopDepth;
                    if ($5->empty()) {
                        yyerrorAt("The body of a while loop is empty, so the loop never ends once its guard holds", $<codeNr>4);
                        delete $5;
                        YYERROR;
                    }
                    $$ = new WhileStmNode($2, $5);
                }
        ;
/* break and continue statements */
breakStm    :   KW_BREAK expectedSemi
                {
                    if (!checkLoopJump("break")) {
                        YYERROR;
                    }
                    $$ = currentSyntaxProg->makeNode(new BreakStmNode());
                }
            ;
continueStm :   KW_CONTINUE expectedSemi
                {
                    if (!checkLoopJump("continue")) {
                        YYERROR;
                    }
                    $$ = currentSyntaxProg->makeNode(new ContinueStmNode());
                }
            ;

/* measurement */
measure :   KW_MEASURE '[' qVar ']'
                {
                    $$ = currentSyntaxProg->makeNode(new MeasExpNode(static_cast<QVarExpNode *>($3)));
                }
        ;

/* a qubit q or an element q[e] of a qubit array, where e is a classical expression */
qVar    :   varName
                {
                    $$ = makeQVar($1, nullptr);
                    if ($$ == nullptr) {
                        YYERROR;
                    }
                }
        |   varName '[' cexp ']'
                {
                    $$ = makeQVar($1, $3);
                    if ($$ == nullptr) {
                        YYERROR;
                    }
                }
        ;

qVarList    :   qVar
                    {
                        $$ = new std::vector<ExpNode *>();
                        $$->push_back($1);
                    }
            |   qVarList ',' qVar
                    {
                        $1->push_back($3);
                        $$ = $1;
                    }
            ;
/* conditional expression with measurement guards and classical conditions */
condExp :   measure KW_EQUAL signedNumber
                {
                    $3 = currentSyntaxProg->makeNode($3);
                    $$ = currentSyntaxProg->makeNode(new CondExpNode($1, RelOpType::EQ, $3));
                    if (!NUM_EXP_NODE($3)->isZeroOrOne()) {
                        yyerror("The measurement result must be 0 or 1");
                        YYERROR;
                    }
                }
        |   cexp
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
        |   run
        |   showPath
        |   showState
        |   showQubitOrder
        |   showBasisProb
        |   showBasisAmp
        |   KW_SHOW IDENTIFIER expectedDot
                {
                    yyerror("Expected 'path', 'state', 'qubit order', 'prob' or 'amp' after 'show'");
                }
        |   setParam
        |   quit
        ;

/* load file */
loadFile    :   KW_LOAD filePath expectedDot
                    {
                        if (FILE *file = fopen($2, "r")) {
                            fclose(file);
                            pendingFiles.push_back($2);
                        } else {
                            yyerror(("Opening file '" + std::string($2) + "': " + strerror(errno)).c_str());
                            free($2);
                        }
                    }
            ;

filePath    :   FILENAME
            ;

/* set showing time, random seed, simulation backend, and the endless-loop check inside atomic blocks */
setParam    :   setShowingTime
            |   setRandomSeed
            |   setBackend
            |   setLoopCheck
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
                            } else {
                                Configuration::seed = NUM_EXP_NODE($4)->getIntVal();
                                Configuration::seedSet = true;
                                interpreter.reseedRuns();
                                std::cout << "Random seed is set to "<< Configuration::seed << "." << std::endl;
                            }
                            delete $4;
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

setLoopCheck    :   KW_SET KW_LOOP KW_CHECK KW_ON expectedDot
                        {
                            Configuration::checkAtomicLoops = true;
                            std::cout << "Loop check is on." << std::endl;
                        }
                |   KW_SET KW_LOOP KW_CHECK KW_OFF expectedDot
                        {
                            Configuration::checkAtomicLoops = false;
                            std::cout << "Loop check is off." << std::endl;
                        }
                ;

/* pcheck command, with an optional depth bound [, d] */
pcheck  :   KW_PCHECK searchParams KW_IN token
                {
                    std::string errMsg;
                    if (!interpreter.existProg($4)) {
                        errMsg = "PCheck in an undefined program: " + std::string($4.name());
                    } else if ($2->first != UNBOUNDED) {
                        errMsg = "A pcheck takes only a depth bound, written [, depth]";
                    } else if ($2->second != UNBOUNDED &&
                               interpreter.getCurrentProg()->getPropTab().getPropTab().count(Token::code("cut")) != 0) {
                        errMsg = "A depth-bounded pcheck labels its cut states \"cut\"; rename the prop cut";
                    }
                    if (!errMsg.empty()) {
                        yyerror(errMsg.c_str());
                        delete $2;
                        YYERROR;
                    }
                    currentSyntaxProg = interpreter.getCurrentProg();
                }
            KW_WITH
            FORMULA_STR
            arguments
            expectedDot
                {
                    interpreter.initializePCheck($4.code(), $7, $8, $2->second);
                    interpreter.executePCheck();
                    delete $2;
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

/* run command: one random execution of a program, whose final state becomes state 0 */
run :   KW_RUN KW_IN token expectedDot
            {
                if (!interpreter.existProg($3)) {
                    yyerror(("Run of an undefined program: " + std::string($3.name())).c_str());
                } else {
                    interpreter.initializeRun($3.code());
                    interpreter.execute();
                }
            }
    ;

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
                                delete $3;
                                YYERROR;
                            }
                            $$ = new std::pair<int, int>(UNBOUNDED, NUM_EXP_NODE($3)->getIntVal());
                            delete $3;
                        }
                |   '[' signedNumber ',' signedNumber ']'
                        {
                            const char *errMsg = nullptr;
                            if (!NUM_EXP_NODE($2)->isInt()) {
                                errMsg = "The number of solutions must be an integer";
                            } else if (!NUM_EXP_NODE($4)->isInt()) {
                                errMsg = "The bounded depth must be an integer";
                            }
                            if (errMsg != nullptr) {
                                yyerror(errMsg);
                                delete $2;
                                delete $4;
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
            |   KW_PROJ '(' qVar ',' basisProp ')'
                    {
                        if (!checkConstQVar($3)) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new PropExpNode(static_cast<QVarExpNode *>($3), $5));
                    }
            |   KW_PROJ '(' qVar ',' qVar ',' bellState ')'
                    {
                        if (!checkConstQVar($3) || !checkConstQVar($5)) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new PropExpNode(static_cast<QVarExpNode *>($3),
                                                                         static_cast<QVarExpNode *>($5), $7));
                    }
            |   KW_SPAN
                    {
                        badKetCoefficient = false;
                    }
                '[' qVarList ']' '{' ketList '}'
                    {
                        std::vector<QVarExpNode *> vars;
                        std::string errMsg;
                        for (auto *qVar: *$4) {
                            auto *ref = static_cast<QVarExpNode *>(qVar);
                            if (!ref->isConstant()) {
                                errMsg = constIndexError(ref);
                                break;
                            }
                            // equal elements are one node
                            if (std::find(vars.begin(), vars.end(), ref) != vars.end()) {
                                errMsg = "Variable " + constQVarName(ref) + " is listed twice in a span";
                                break;
                            }
                            vars.push_back(ref);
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

ketExp  :   signedKetTerm
        |   ketExp '+' signedKetTerm
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::ADD, $1, $3));
                }
        |   ketExp '-' signedKetTerm
                {
                    $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::SUB, $1, $3));
                }
        ;

/* a ket term with any signs before it, as in |0> + -1 . |1> */
signedKetTerm   :   ketTerm
                |   '-' signedKetTerm
                        {
                            $$ = currentSyntaxProg->makeNode(new OpExpNode(OpExpType::MINUS, nullptr, $2));
                        }
                |   '+' signedKetTerm
                        {
                            $$ = $2;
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
        |   '+' scalar  %prec UMINUS
                {
                    $$ = $2;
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
            |   KW_INIT '[' qVar ']'
                    {
                        if (!checkConstQVar($3)) {
                            YYERROR;
                        }
                        $$ = currentSyntaxProg->makeNode(new InitExpNode(static_cast<QVarExpNode *>($3)));
                    }
            ;

/* the show commands run after the dot: report errors without YYERROR (see item) */
showPath    :   KW_SHOW KW_PATH signedNumber expectedDot
                    {
                        if (!isStateId(NUM_EXP_NODE($3))) {
                            yyerror("State ID must be a natural number for showing the path");
                        } else {
                            interpreter.showPath(NUM_EXP_NODE($3)->getIntVal());
                        }
                        delete $3;
                    }
            ;

showState   :   KW_SHOW KW_STATE signedNumber expectedDot
                    {
                        if (!isStateId(NUM_EXP_NODE($3))) {
                            yyerror("State ID must be a natural number for showing the state");
                        } else {
                            interpreter.showState(NUM_EXP_NODE($3)->getIntVal());
                        }
                        delete $3;
                    }
            ;

showQubitOrder  :   KW_SHOW KW_QUBIT IDENTIFIER expectedDot
                        {
                            if (std::strcmp($3.name(), "order") == 0) {
                                interpreter.showQubitOrder();
                            } else {
                                yyerror("Expected 'order' after 'show qubit'");
                            }
                        }
                ;

showBasisProb   :   KW_SHOW KW_PROB KW_OF KW_BASIS BASIS_STR KW_IN KW_STATE signedNumber expectedDot
                        {
                            if (!isStateId(NUM_EXP_NODE($8))) {
                                yyerror("State ID must be a natural number for showing the state");
                            } else if (const auto *prog = interpreter.getSearchedProg();
                                       prog != nullptr && prog->getNqubits() != strlen($5)) {
                                yyerror("The length of the basis string does not match the number of qubits");
                            } else {
                                interpreter.showBasisInfo(NUM_EXP_NODE($8)->getIntVal(), $5);
                            }
                            free($5);
                            delete $8;
                        }
                ;

showBasisAmp   :   KW_SHOW KW_AMP KW_OF KW_BASIS BASIS_STR KW_IN KW_STATE signedNumber expectedDot
                        {
                            if (!isStateId(NUM_EXP_NODE($8))) {
                                yyerror("State ID must be a natural number for showing the state");
                            } else if (const auto *prog = interpreter.getSearchedProg();
                                       prog != nullptr && prog->getNqubits() != strlen($5)) {
                                yyerror("The length of the basis string does not match the number of qubits");
                            } else {
                                interpreter.showBasisInfo(NUM_EXP_NODE($8)->getIntVal(), $5, false);
                            }
                            free($5);
                            delete $8;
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
    yyerrorAt(s, yylineno);
}

static void yyerrorAt(const char *s, int line)
{
    if (Configuration::systemMode == LOADING_FILE_MODE) {
        std::cout << Tty(Tty::RED) << "Error: " << s << " at line " << line << Tty(Tty::RESET) << std::endl;
    } else {
        std::cout << Tty(Tty::RED) << "Error: " << s << Tty(Tty::RESET) << std::endl;
    }
}

static bool checkLoopJump(const char *keyword)
{
    if (loopDepth == 0) {
        yyerror((std::string(keyword) + " is not inside a loop").c_str());
        return false;
    }
    if (loopDepth == atomicLoopBase) {
        yyerror((std::string(keyword) + " would leave its atomic block").c_str());
        return false;
    }
    return true;
}

static const char *loopJumpName(StmNode *stm)
{
    if (auto *breakStm = dynamic_cast<BreakStmNode *>(stm); breakStm != nullptr) {
        return breakStm->getName();
    }
    if (auto *continueStm = dynamic_cast<ContinueStmNode *>(stm); continueStm != nullptr) {
        return continueStm->getName();
    }
    return nullptr;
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

// the value of an integer literal with any minus signs before it
static bool literalValue(ExpNode *exp, long &value)
{
    if (auto *num = NUM_EXP_NODE(exp); num != nullptr && num->getType() == NumType::INT) {
        value = num->getIntVal();
        return true;
    }
    if (auto *op = dynamic_cast<OpExpNode *>(exp); op != nullptr && op->getType() == OpExpType::MINUS &&
                                                   literalValue(op->getRight(), value)) {
        value = -value;
        return true;
    }
    return false;
}

static QVarExpNode *makeQVar(const Token &token, ExpNode *index)
{
    if (!checkQVar(token)) {
        return nullptr;
    }
    auto *var = currentSyntaxProg->lookupVar(token);
    const std::string name = token.name();
    if (index == nullptr) {
        if (var->isArray()) {
            yyerror(("Array " + name + " needs an index").c_str());
            return nullptr;
        }
        return currentSyntaxProg->makeNode(new QVarExpNode(var));
    }
    if (!var->isArray()) {
        yyerror(("Variable " + name + " is not an array").c_str());
        return nullptr;
    }
    if (long value = 0; literalValue(index, value)) {
        if (value < 0 || value >= var->getArraySize()) {
            yyerror(("Index " + std::to_string(value) + " is out of range for " + name + " (size " +
                     std::to_string(var->getArraySize()) + ")").c_str());
            return nullptr;
        }
        // q[-0] and q[0] are one element, so they are one node
        index = currentSyntaxProg->makeNode(new NumExpNode(NumType::INT, std::to_string(value).c_str()));
    }
    return currentSyntaxProg->makeNode(new QVarExpNode(var, index));
}

static std::string constIndexError(QVarExpNode *ref)
{
    return "The index of " + std::string(Token::name(ref->getVar()->getName())) + " in a property must be a number";
}

static bool checkConstQVar(ExpNode *qVar)
{
    auto *ref = static_cast<QVarExpNode *>(qVar);
    if (!ref->isConstant()) {
        yyerror(constIndexError(ref).c_str());
        return false;
    }
    return true;
}

static std::string constQVarName(ExpNode *qVar)
{
    auto *ref = static_cast<QVarExpNode *>(qVar);
    std::string name = Token::name(ref->getVar()->getName());
    if (ref->getIndex() != nullptr) {
        name += "[" + std::to_string(ref->constIndex()) + "]";
    }
    return name;
}

static std::string checkQInitValue(const std::string &name, ExpNode *value)
{
    if (NUM_EXP_NODE(value) != nullptr) {
        return name + " is a qubit; initialize it with a ket or random";
    }
    if (auto *ket = dynamic_cast<KetExpNode *>(value); ket != nullptr && ket->getType() == KetType::KET_RANDOM) {
        return "";
    }
    const int width = SpanExpNode::ketWidth(value);
    if (width < 0) {
        return "The initial value of " + name + " adds kets on different numbers of qubits";
    }
    if (width != 1) {
        return "The initial value of " + name + " is on " + std::to_string(width) + " qubits; an initializer sets one qubit";
    }
    return "";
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

static bool isStateId(NumExpNode *num)
{
    return num->isInt() && num->getIntVal() >= 0;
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

static std::pair<ExpNode *, ExpNode *> *makeRatio(const char *text)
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
        return new std::pair<ExpNode *, ExpNode *>(dividend, divisor);
    } catch (const std::out_of_range &e) {
        yyerror(e.what());
        return nullptr;
    }
}
