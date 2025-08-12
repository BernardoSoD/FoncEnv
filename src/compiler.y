
%{
#include <stdio.h>
#include <corecrt.h>
#include <ctype.h>
#include <limits.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdalign.h>
#include "src/arena.h"
#include "src/symbolTable.h"
#include "src/logging.h"

extern Symbol symbolTable[];
extern Fonc foncs[];
extern u8* memory;
extern int yylex();
extern int yyparse();
extern FILE *yyin;

extern int line;
extern int column;

Program prog = { 0 };

bool isFoncsAlreadyDefined(){
	for (u32 i = 0; i < foncsSize; i++)
		if(foncs[i]) return true;
	return false;
}

typedef struct FoncData{
   Symbol* foncSymbol;
   bool misalignSpecialCase;
   u32 originalAlignedAddress;
   u32 foncAlignedAddress;
}FoncData;

typedef struct VarAnalysis{
   u32 typeIdx;
   u32 address;
   u8 pointerLevel;
   bool onData;
   u8 allocatedPointer;
}VarAnalysis;

ArrayImpl(ArrayVarArray, ArrayVar)
ArrayDecl(ArenaArray, Arena)
ArrayImpl(ArenaArray, Arena)
ArrayDecl(TypeIDArray, TypeID)
ArrayImpl(TypeIDArray, TypeID)
ArrayDecl(FDArray, FoncData)
ArrayImpl(FDArray, FoncData)
ArrayDecl(u32Matrix, u32Array)
ArrayImpl(u32Matrix, u32Array)
ArrayDecl(VarAnalysisArray, VarAnalysis)
ArrayImpl(VarAnalysisArray, VarAnalysis)

#define ifStr "if"
#define elifStr "elif"
#define whileStr "while"
#define retVarStr "retVar"
#define mainStr "main"
#define dataStr "data"
#define enumStr "enum"
#define typeStr "type"
#define foncStr "fonc"
#define unionStr "union"
#define newStr "new"
#define setStr "set"
#define returnStr "ret"
#define globalScopeStr "g"
#define arrayStr "array"
#define typeSizeStr "typeSize"
#define arraySizeStr "arraySize"
#define typeAlignStr "typeAlign"
#define andStr "and"
#define orStr "or"
#define breakStr "break"
#define doNothingStr "doNothing"
char* primitiveFoncs[] = { globalScopeStr, dataStr, mainStr, enumStr, typeStr, foncStr, newStr, setStr, returnStr, unionStr, breakStr, continueStr, doNothingStr };
char* primitiveFoncsBool[] = { ifStr, elifStr, whileStr };
Symbol* globalScopeSymb;
Symbol* mainScopeSymb;
u32 u8TypeIdx;
u32 i32TypeIdx;
u32 u32TypeIdx;
u32 i64TypeIdx;
u32 u64TypeIdx;
u32 f32TypeIdx;
u32 f64TypeIdx;
TypeIDArray currentTypesExpected;
u32 currentTypeExpIdx = 0;
#define currentTypeExpected (currentTypesExpected.arr[currentTypeExpIdx])
Arena forwardArena;
Symbol* currentSymbolBeingFilled;
bool foncBeingFilled = false;
Symbol newVar;
ArenaArray stks;
char* currentScope;
u32 currentScopeLen;
#define currentStk (&stks.arr[stks.count - 1])
FDArray foncDataStk;
VarAnalysisArray varsStk;
#define currentVar (&varsStk.arr[varsStk.count -1])
u32 currentFoncNextInstAdd;
u32 currentVarStkAdd;
u32 currentvOffset;
u32Array instIdxs;
u32Matrix scopesBreakIdxs;
#define thisScopeBreakIdxs (&scopesBreakIdxs.arr[scopesBreakIdxs.count - 1])
TypeID currentTypeID;
bool fillingDataKeyword = false;
bool arrayKeywordCalled = false;
const char* logMsgDt = "DataAllocated a constant of type: ";
const char* logMsgDt2 = ", value: ";
const char* logMsgDt3 = ", address: ";
ArrayVarArray arrayVars;

#define MISSING_ARGS_ERROR { yyerror("Missing argument(s)"); YYABORT; }
#define UNKNOWN_SYMBOL_ERROR { yyerror("Unknown Symbol"); YYABORT; }
#define WRONG_TYPE_ERROR(num) { fprintf(stderr, "Error: Wrong type: %d ", num); yyerror(""); YYABORT; }
#define SIGNEDV_FOR_UDATA_ERROR { yyerror("Signed value for Unsigned Data"); YYABORT; }
#define VALUE_OVERFLOW_ERROR { yyerror("Value overflow"); YYABORT; }
#define VALUE_UNDERFLOW_ERROR { yyerror("Value underflow"); YYABORT; }
#define INVALID_VALUE_ERROR { yyerror("Invalid value"); YYABORT; }
#define FONC_DOESNT_RETURN_ERROR { yyerror("Function doesnt return"); YYABORT; }
#define FONC_UNDECLARED_ERROR { yyerror("Function isnt declared"); YYABORT; }
#define FONC_MUSTNT_RETURN { yyerror("Function must not return"); YYABORT; }
#define FONC_ALREADY_DECLARED_ERROR { yyerror("Function previously declared"); YYABORT; }
#define INVALID_NAME_ERROR(num) { fprintf(stderr, "Error: Invalid name: %d ", num); yyerror(""); YYABORT; }
#define ENTRYPOINT_ERROR { yyerror("Error: There's already another entrypoint in the program"); YYABORT; }
#define VARIABLE_ALREADY_EXISTS_ERROR { yyerror("Variable already exists"); YYABORT; }
#define CANT_SET_GLOBAL_VAR { yyerror("Cant set global var"); YYABORT; }
#define CANT_GET_ADDRESS_OF_GLOBAL_VAR { yyerror("Cant get address of global var"); YYABORT; }
#define MAIN_CANT_RETURN { yyerror("main cant return"); YYABORT; }
#define BREAK_OUTSIDE_LOOP { yyerror("break outside loop"); YYABORT; }
#define ARRAY_KEYWORD_CALLED_ERROR { yyerror("to avoid misuse of global array buffers you can only define them right before a main() procedure"); YYABORT; }

void addCommand(Program* p, u32 command){
	p->lastCommandIdx = p->instructions.count;
	u32ArrayAdd(&p->instructions, command);
	p->commandCount++;
}

bool isTypeIDEqual(TypeID x, TypeID y){
   return (x.typeIdx == y.typeIdx && x.pointerLevel == y.pointerLevel);
}

bool isTypeIDAllowed(Symbol* foncS, TypeID x, TypeID y){
   bool permission = isTypeIDEqual(x, y);
   // This is to enable implicit casting
   //! Special functionality for ArenaAllocAlign !!!
   if (!permission && x.pointerLevel > 0 && y.pointerLevel > 0 && isBufferEqual(foncS->name, foncS->nameLen, "ArenaAllocAlign", strlen("ArenaAllocAlign")))
      permission = true;
   return permission;
}

void yyerror(const char *msg) {
    fprintf(stderr, "error: %s in line %d, column %d\n", msg, line, column);
}

void changeTypeExpectedToItsComponents(TypeID2Array* comps){ //todo this should have been stack based
   while (currentTypesExpected.count + comps->count - 1 > currentTypesExpected.size){
      TypeIDArrayResize(&currentTypesExpected, currentTypesExpected.size * 2);
   }
   u32 howManyTypeIDsAfterCurrent = currentTypesExpected.count - currentTypeExpIdx - 1;
   memcpy(&currentTypesExpected.arr[currentTypeExpIdx + comps->count], 
      &currentTypesExpected.arr[currentTypeExpIdx + 1], howManyTypeIDsAfterCurrent * sizeof(TypeID));
   for(u32 i = currentTypeExpIdx; i < currentTypeExpIdx + comps->count; i++){
      currentTypesExpected.arr[i] = comps->arr[i - currentTypeExpIdx].t;
   }
   currentTypesExpected.count += comps->count - 1;
}

// NOTE: arrcstr must be initialized with c8ArrayNew before calling this function
void componentsToCStr(c8Array* arrcstr, TypeID2Array compsArray){
   for (u32 i = 0; i < compsArray.count; i++){
      TypeID2 tt2 = compsArray.arr[i];
      TypeID tt = tt2.t;
      Symbol* typeS2 = &symbolTable[tt.typeIdx];
      for (u32 j = 0; j < typeS2->nameLen; j++)
         c8ArrayAdd(arrcstr, typeS2->name[j]);
      for (u32 j = 0; j < tt.pointerLevel; j++)
         c8ArrayAdd(arrcstr, '*');
      c8ArrayAdd(arrcstr, ' ');
      for (u32 j = 0; j < tt2.nameLen; j++)
         c8ArrayAdd(arrcstr, tt2.name[j]);
      if (i != compsArray.count - 1){
         c8ArrayAdd(arrcstr, ',');
         c8ArrayAdd(arrcstr, ' ');
      }
   }
   c8ArrayAdd(arrcstr, '\0');
}



int main(int argc, char **argv) {
   if (argc < 2) {
      printf("syntax: %s filename\n", argv[0]);
      return -1;
   }
   yyin = fopen(argv[1], "r");
   if (!yyin) {
      printf("File not found: %s", argv[1]);
      return -1;
   }
   for (int i = 2; i < argc; i++){
      char* arg = argv[i];
      int arglen = strlen(arg);
      if (arglen == 2 && arg[0] == '-'){
         if (arg[1] == 'l'){
            if (enableLogging() != 0) return -1;
         }
         else if (arg[1] == 'i'){
            hashingInit();
            initInterpretStuffAndSymbols(isFoncsAlreadyDefined());
            interpret("codigoSaida.prog");
            return 0;
         }
      }
   }
   int r = yyparse();
   for (int i = 2; i < argc; i++){
      char* arg = argv[i];
      int arglen = strlen(arg);
      if (arglen == 2 && arg[0] == '-'){
         if (arg[1] == 's')
            printSymbolTable(prog.data.buf, false);
         else if (arg[1] == 'S')
            printSymbolTable(prog.data.buf, true);
         else if (arg[1] == 'd')
            printInstructions(prog.instEntryPoint, prog.instructions.count, prog.instructions.arr);
         else if (arg[1] == 'v'){
            if (r == 0)
               r = analyseAndPreInterpretIntermediateCode("codigoSaida.prog", prog.commandCount, prog.lastCommandIdx);
         }
      }
   }
   if (r == 0)
      interpret("codigoSaida.prog");
   return r;
}

%}

%token INTEGER REAL ALPHANUM FONC POINTER STRING CHARACTER OPENINGPARENTHESIS CLOSINGPARENTHESIS OPENBRACKETS
%token CLOSEBRACKETS DATAKEYWORD NEWKEYWORD SETKEYWORD FONCKEYWORD TYPEKEYWORD MAINKEYWORD RETKEYWORD
%token IFKEYWORD WHILEKEYWORD AMPERSAND OPENSQBRACKETS CLOSESQBRACKETS ARRAYKEYWORD DOT VOIDKEYWORD
%token BREAKKEYWORD COMMA ERROR

%define parse.error detailed
%locations

%union{
	char name[256];
   char* name2;
   signed long long number;
	double real;
	char character;
}

%type <name2> STRING
%type <name> FONC ALPHANUM POINTER
%type <number> INTEGER
%type <real> REAL
%type <character> CHARACTER

%start programa

%locations

%%

programa: 
   {
      // Inicializando dados (estruturas que representam o programa e tabela de simbolos)
      prog = (Program){ 0 };
		hashingInit();
      memset(symbolTable, 0, symbolTableSize * sizeof(Symbol));
      // Inicializando tabela de simbolos com tipos primitivos e funções nativas
      for (u32 i = 0; i < sizeof(primitiveFoncs)/sizeof(primitiveFoncs[0]); i++){
         Symbol* s = foncSymbolRegister(primitiveFoncs[i], true, false);
         TypeID2ArrayNew(&s->u.f.foncArgs, 0);
      }
      initPrimitiveTypesSymbols();
      u32 arg0StrLen = strlen(arg0Str);
      {
         Symbol* sArray = foncSymbolRegister(arrayStr, true, true);
         TypeID2ArrayNew(&sArray->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&sArray->u.f.foncArgs, (TypeID2){ { hashStrG("u8") - symbolTable, 1 }, arg0Str, arg0StrLen });
      }
      {
         Symbol* s = foncSymbolRegister(typeSizeStr, true, true);
         TypeID2ArrayNew(&s->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){ { hashStrG("u32") - symbolTable, 0 }, arg0Str, arg0StrLen });
      }
      {
         Symbol* s = foncSymbolRegister(typeAlignStr, true, true);
         TypeID2ArrayNew(&s->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){ { hashStrG("u32") - symbolTable, 0 }, arg0Str, arg0StrLen });
      }
      {
         Symbol* s = foncSymbolRegister(arraySizeStr, true, true);
         TypeID2ArrayNew(&s->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){ { hashStrG("u32") - symbolTable, 0 }, arg0Str, arg0StrLen });
      }
      {
         Symbol* sAnd = foncSymbolRegister(andStr, true, true);
         TypeID2ArrayNew(&sAnd->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&sAnd->u.f.foncArgs, (TypeID2){ { hashStrG("u8") - symbolTable, 0 }, arg0Str, arg0StrLen });
      }
      {
         Symbol* sOr = foncSymbolRegister(orStr, true, true);
         TypeID2ArrayNew(&sOr->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&sOr->u.f.foncArgs, (TypeID2){ { hashStrG("u8") - symbolTable, 0 }, arg0Str, arg0StrLen });
      }
      for (u32 i = 0; i < sizeof(primitiveFoncsBool)/sizeof(primitiveFoncsBool[0]); i++){
         Symbol* s = foncSymbolRegister(primitiveFoncsBool[i], true, false);
         TypeID2ArrayNew(&s->u.f.foncArgs, 1);
         TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){ { hashStrG("u8") - symbolTable, 0 }, arg0Str, arg0StrLen });
         s->u.f.foncAlign = hashStrG("u8")->u.t.td.align;
      }
      initInterpretStuffAndSymbols(isFoncsAlreadyDefined());
      {
         ArenaInit(&prog.data, malloc(initialMemorySize), initialMemorySize);
      }
      globalScopeSymb = hashST(globalScopeStr, strlen(globalScopeStr), globalScopeStr, strlen(globalScopeStr));
      mainScopeSymb = hashST(mainStr, strlen(mainStr), globalScopeStr, strlen(globalScopeStr));
      { // putting the NULL constant in code
         char* NULLStr = "NULL";
         TypeID type = { hashStrG("u8") - symbolTable, 1 };
         TypeDimensions td = getTypeDimensions(type);
         Symbol nullSymbol = { 
            .name = NULLStr,
            .nameLen = strlen(NULLStr),
            .scopeSymbolIdx = globalScopeSymb - symbolTable,
            .type = VAR_ID,
            .u.v = {
               .typeIdx = type.typeIdx,
               .pointerLevel = type.pointerLevel,
               .onData = true,
               .addressOffset = ((u8*)DataAllocAlign(&prog.data, td.size, td.align)) - prog.data.buf
            }
         };
         Symbol* s = hashStrG(NULLStr);
         *s = nullSymbol;
         *((u64*)&prog.data.buf[nullSymbol.u.v.addressOffset]) = 0;
      }
      u32ArrayNew(&prog.instructions, 512);
      u32ArrayNew(&prog.startBlockIdxs, 512);
      u32ArrayNew(&prog.endBlockIdxs, 512);
      u32ArrayNew(&prog.expressionEndIdxs, 512);
      u32ArrayNew(&instIdxs, 512);
      u32MatrixNew(&scopesBreakIdxs, 16);
      u8TypeIdx = hashStrG("u8") - symbolTable;
      i32TypeIdx = hashStrG("i32") - symbolTable;
      u32TypeIdx = hashStrG("u32") - symbolTable;
      i64TypeIdx = hashStrG("i64") - symbolTable;
      u64TypeIdx = hashStrG("u64") - symbolTable;
      f32TypeIdx = hashStrG("f32") - symbolTable;
      f64TypeIdx = hashStrG("f64") - symbolTable;
      ArenaArrayNew(&stks, 8);
      VarAnalysisArrayNew(&varsStk, 8);
      TypeIDArrayNew(&currentTypesExpected, 64);
      FDArrayNew(&foncDataStk, 64);
      ArrayVarArrayNew(&arrayVars, 4);
      logging("s", "Initialized important data and started compilation\n");
	}
	processos {
      alignType(&prog.data, 4, true);
      alignType(&prog.data, 8, true);
      alignType(&prog.data, 16, true); // Caso depois exista algum tipo que necessite de 16 pra alinhar
      u8* zeroBuf = alloca(stackSize);
      memset(zeroBuf, 0, stackSize);
      if (!prog.foundMain) prog.instEntryPoint = UINT32_MAX;
      char* outputFileName = "codigoSaida.prog";
      saveProgFile(outputFileName, prog.data.buf, prog.data.curr_offset, NULL, 0, zeroBuf, stackSize, prog.instEntryPoint, 
         prog.instructions.count, prog.instructions.arr, &prog.startBlockIdxs, &prog.endBlockIdxs, &prog.expressionEndIdxs);
      logging("sss","Saved the code in ", outputFileName, " and finished compilation successfully");
      YYACCEPT;
   }

processos: | processo processos

processo: DATAKEYWORD type ALPHANUM 
   {
      //todo UNIONKEYWORD, elif, and, or, includeAs(alias, fileLocation), typeSize, arraySize, typeAlign, fonckeyword case when not defining fonc
      //todo sera q while dentro de while e if dentro de if ta funcionando certinho?
      //todo corrigir a variavel q eh definida dentro de um escopo interno e pode ser usada fora dele -> new n podera ser usado dentro de while e ifs
      TypeDimensions td = getTypeDimensions(currentTypeID);
      u32 addressOffset = alignType(&prog.data, td.align, true) - prog.data.buf;
      forwardArena = prog.data;
      DataAllocAlign(&forwardArena, td.size, td.align);
      prog.data.buf = forwardArena.buf; // Necessario para os casos em q houve resize
      prog.data.buf_len = forwardArena.buf_len;
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, currentTypeID);
      fillingDataKeyword = true;

      u32 varNameLen = strlen($3);
      char* varName = malloc(varNameLen);
      memcpy(varName, $3, varNameLen);
      Symbol* dataS = getSymbol(varName, varNameLen, globalScopeStr, strlen(globalScopeStr));
      if (dataS->name) VARIABLE_ALREADY_EXISTS_ERROR;
      *dataS = (Symbol){
         .name = varName,
         .nameLen = varNameLen,
         .scopeSymbolIdx = globalScopeSymb - symbolTable,
         .type = VAR_ID,
         .u.v = {
            .typeIdx = currentTypeID.typeIdx,
            .pointerLevel = currentTypeID.pointerLevel,
            .onData = true,
            .addressOffset = addressOffset,
         }
      };
      currentSymbolBeingFilled = dataS;
      strToCStr(varNameCStr, varName, varNameLen);
      Symbol* typeS = &symbolTable[currentTypeID.typeIdx];
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      pointerLevelCStr(typePLCStr, currentTypeID.pointerLevel);
      logging("ssssssuc", "Creating data constant, name: ", varNameCStr, ", type: ", typeCStr, typePLCStr, ", address: ", addressOffset, '\n');
   } dataParameter CLOSINGPARENTHESIS {
      prog.data.curr_offset = forwardArena.curr_offset;
      fillingDataKeyword = false;
	}
   | TYPEKEYWORD ALPHANUM {
      u32 typeNameLen = strlen($2);
      char* typeName = malloc(typeNameLen);
      memcpy(typeName, $2, typeNameLen);
      Symbol* s = getSymbolG(typeName, typeNameLen);
      if (s->name) INVALID_NAME_ERROR(4);
      *s = (Symbol){
         .name = typeName,
         .nameLen = typeNameLen,
         .scopeSymbolIdx = globalScopeSymb - symbolTable,
         .type = TYPE_ID,
         .u.t.isUnion = false,
         .u.t.td.align = 0,
      };
      TypeID2ArrayNew(&s->u.t.types, 1);
      currentSymbolBeingFilled = s;
      foncBeingFilled = false;
      logging("ssc", "Creating a new type, name: ", $2, '\n');
   } typeAndIDs CLOSINGPARENTHESIS {
      Arena typeArena;
		ArenaInit(&typeArena, NULL, UINT32_MAX);
      Type* ty = &currentSymbolBeingFilled->u.t;
      strToCStr(typeCStr, currentSymbolBeingFilled->name, currentSymbolBeingFilled->nameLen);
      logging("sss", "Type ", typeCStr, " field addresses: [");
      for(u32 i = 0; i < ty->types.count; i++){
         TypeID t = ty->types.arr[i].t;
         TypeDimensions td = getTypeDimensions(t);
         u32 address = (u64) StackAllocAlign(&typeArena, td.size, td.align);
         logging("u", address);
         if (ty->td.align < td.align) ty->td.align = td.align;
         if (i != ty->types.count - 1)
            logging("s", ", ");
      }
      // Fix to have the struct sized correctly for cases when we allocate them sequentially
		ty->td.size = alignForward(typeArena.curr_offset, ty->td.align);
      logging("susuc", "], size: ", ty->td.size, ", align: ", ty->td.align, '\n');
   }
   | FONCKEYWORD type2 ALPHANUM{
      if (arrayKeywordCalled) ARRAY_KEYWORD_CALLED_ERROR;
      u32 foncNameLen = strlen($3);
      char* foncName = malloc(foncNameLen);
      memcpy(foncName, $3, foncNameLen);
      Symbol* s = getSymbolG(foncName, foncNameLen);
      if (s->name) INVALID_NAME_ERROR(3);
      bool returns = true;
      if (currentTypeID.typeIdx == 0 && currentTypeID.pointerLevel == 255) returns = false;
      *s = (Symbol){
         .name = foncName,
         .nameLen = foncNameLen,
         .scopeSymbolIdx = globalScopeSymb - symbolTable,
         .type = FONC_ID,
         .u.f.returns = returns,
      };
      TypeID2ArrayNew(&s->u.f.foncArgs, 1);
      if (returns)
         TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){ .t = currentTypeID, .name = retVarStr, .nameLen = strlen(retVarStr) });
      currentSymbolBeingFilled = s;
      foncBeingFilled = true;
      ArenaArrayAdd(&stks, (Arena){ 0 });
      ArenaInit(currentStk, NULL, stackSize);
      currentScope = foncName;
      currentScopeLen = foncNameLen;
      char* logMsg = "Creating a new fonc, name: ";
      if (returns){
         Symbol* typeS = &symbolTable[currentTypeID.typeIdx];
         strToCStr(typeCStr, typeS->name, typeS->nameLen);
         pointerLevelCStr(typePLCStr, currentTypeID.pointerLevel);
         logging("sssssc", logMsg, $3, ", returns ", typeCStr, typePLCStr, '\n');
      } else {
         logging("sss", logMsg, $3, ", returns nothing\n");
      }
   } typeAndIDsN CLOSINGPARENTHESIS {
      if (currentSymbolBeingFilled->u.f.definedInstIdx) FONC_ALREADY_DECLARED_ERROR;
      u32 foncSymbolIdx = currentSymbolBeingFilled - symbolTable;
      u32 align = 0;
      strToCStr(foncCStr, currentSymbolBeingFilled->name, currentSymbolBeingFilled->nameLen);
      logging("sss", "Fonc ", foncCStr, " args addresses: [");
      for (u32 i = 0; i < currentSymbolBeingFilled->u.f.foncArgs.count; i++){
         TypeID2 foncArg = currentSymbolBeingFilled->u.f.foncArgs.arr[i];
         TypeDimensions td = getTypeDimensions(foncArg.t);
         u32 address = (u64) StackAllocAlign(currentStk, td.size, td.align);
         if (td.align > align) align = td.align;
         Symbol* s = getSymbol(foncArg.name, foncArg.nameLen, currentScope, currentScopeLen);
         *s = (Symbol){
            .name = foncArg.name,
            .nameLen = foncArg.nameLen,
            .scopeSymbolIdx = foncSymbolIdx,
            .type = VAR_ID,
            .u.v = {
               .onData = false,
               .typeIdx = foncArg.t.typeIdx,
               .pointerLevel = foncArg.t.pointerLevel,
               .addressOffset = address,
            }
         };
         logging("u", address);
         if (i != currentSymbolBeingFilled->u.f.foncArgs.count - 1)
            logging("s", ", ");
      }
      currentFoncNextInstAdd = (u64) StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
      currentSymbolBeingFilled->u.f.foncAlign = align;
      currentSymbolBeingFilled->u.f.fu.instIdx = prog.instructions.count;
	   currentSymbolBeingFilled->u.f.definedInstIdx = true;
      //todo foncMustReturn? assurance
      logging("susuc", "], foncAlign: ", align, ", instIdx: ", prog.instructions.count, '\n');
   } OPENBRACKETS processosInternos CLOSEBRACKETS {
      currentSymbolBeingFilled->u.f.foncAlign = currentStk->highestAlign;
      currentSymbolBeingFilled->u.f.lastRetInstIdx = prog.instructions.count;
      addCommand(&prog, RET_C);
		u32ArrayAdd(&prog.instructions, currentFoncNextInstAdd);
      ArenaArrayDelete(&stks, stks.count - 1);
   }
   | MAINKEYWORD CLOSINGPARENTHESIS OPENBRACKETS {
      if (prog.foundMain) ENTRYPOINT_ERROR;
      prog.foundMain = true;
      prog.instEntryPoint = prog.instructions.count;
      ArenaArrayAdd(&stks, (Arena){ 0 });
      ArenaInit(currentStk, NULL, stackSize);
      currentScope = mainStr;
      currentScopeLen = strlen(mainStr);
      logging("s", "Started compiling main procedure\n");
   } processosInternos CLOSEBRACKETS {
      ArenaArrayDelete(&stks, stks.count - 1);
   }

processoInterno: WHILEKEYWORD {
      u32ArrayAdd(&prog.startBlockIdxs, prog.instructions.count);
      ArenaArrayAdd(&stks, *currentStk);
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, (TypeID){ u8TypeIdx, 0 });
      currentvOffset = (u64) alignType(currentStk, alignof(u8), false);
      u32ArrayAdd(&instIdxs, prog.instructions.count);
      logging("suc", "Starting a while loop condition, instIdx: ", prog.instructions.count, '\n');
   } valor CLOSINGPARENTHESIS {
      addCommand(&prog, JMP2S_C);
		u32ArrayAdd(&prog.instructions, currentvOffset);
      u32ArrayAdd(&instIdxs, prog.instructions.count);
      u32ArrayAdd(&prog.instructions, 0);
      u32Array breakIdxs;
      u32ArrayNew(&breakIdxs, 8);
      u32MatrixAdd(&scopesBreakIdxs, breakIdxs);
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
      logging("suc", "Finished a while loop condition, instIdx: ", prog.instructions.count, '\n');
   } OPENBRACKETS processosInternos CLOSEBRACKETS {
      addCommand(&prog, JMPT_C);
      u32 instIdx = instIdxs.arr[instIdxs.count - 1];
      u32ArrayDelete(&instIdxs, instIdxs.count - 1);
		u32ArrayAdd(&prog.instructions, instIdxs.arr[instIdxs.count - 1]);
      u32ArrayDelete(&instIdxs, instIdxs.count - 1);
      prog.instructions.arr[instIdx] = prog.instructions.count;
      u32Array* breakIdxs = thisScopeBreakIdxs;
      for (u32 i = 0; i < breakIdxs->count; i++)
         prog.instructions.arr[breakIdxs->arr[i]] = prog.instructions.count;
      free(breakIdxs->arr);
      u32MatrixDelete(&scopesBreakIdxs, scopesBreakIdxs.count - 1);
      ArenaArrayDelete(&stks, stks.count - 1);
      u32ArrayAdd(&prog.endBlockIdxs, prog.lastCommandIdx);
      logging("suc", "Finished a while body, instIdx: ", prog.instructions.count, '\n');
   }
   | IFKEYWORD {
      u32ArrayAdd(&prog.startBlockIdxs, prog.instructions.count);
      ArenaArrayAdd(&stks, *currentStk);
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, (TypeID){ u8TypeIdx, 0 });
      currentvOffset = (u64) alignType(currentStk, alignof(u8), false);
      logging("suc", "Starting a if condition, instIdx: ", prog.instructions.count, '\n');
   } valor CLOSINGPARENTHESIS {
      addCommand(&prog, JMP2S_C);
      u32ArrayAdd(&prog.instructions, currentvOffset);
      u32ArrayAdd(&instIdxs, prog.instructions.count);
      u32ArrayAdd(&prog.instructions, 0);
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
      logging("suc", "Finished a if condition, instIdx: ", prog.instructions.count, '\n');
   } OPENBRACKETS processosInternos CLOSEBRACKETS {
      prog.instructions.arr[instIdxs.arr[instIdxs.count - 1]] = prog.instructions.count;
      u32ArrayDelete(&instIdxs, instIdxs.count - 1);
      ArenaArrayDelete(&stks, stks.count - 1);
      u32ArrayAdd(&prog.endBlockIdxs, prog.lastCommandIdx);
      logging("suc", "Finished a if body, instIdx: ", prog.instructions.count, '\n');
   }
   | RETKEYWORD {
      Symbol* scopeSymb = hashST(currentScope, currentScopeLen, globalScopeStr, strlen(globalScopeStr));
      if (scopeSymb == mainScopeSymb) MAIN_CANT_RETURN; //todo we could put main to return to stop execution of programs...
      ArenaArrayAdd(&stks, *currentStk);
      if (scopeSymb->u.f.returns){
         TypeID rtype = scopeSymb->u.f.foncArgs.arr[0].t;
         TypeDimensions td = getTypeDimensions(rtype);
         currentVarStkAdd = (u64) alignType(currentStk, td.align, false);
         currentTypeExpIdx = 0;
         currentTypesExpected.count = 0;
         TypeIDArrayAdd(&currentTypesExpected, rtype);
      }
      strToCStr(foncCStr, currentScope, currentScopeLen);
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
      logging("ssc", "Returning from fonc: ", foncCStr, '\n');
   } valoresN CLOSINGPARENTHESIS {
      Symbol* scopeSymb = hashST(currentScope, currentScopeLen, globalScopeStr, strlen(globalScopeStr));
      if (scopeSymb->u.f.returns){
         TypeDimensions td = getTypeDimensions(scopeSymb->u.f.foncArgs.arr[0].t);
         addCommand(&prog, MOVSS_C);
         u32ArrayAdd(&prog.instructions, 0);
         u32ArrayAdd(&prog.instructions, currentVarStkAdd);
         u32ArrayAdd(&prog.instructions, td.size);
      }
      addCommand(&prog, RET_C);
      Arena tempStk = { 0 };
		ArenaInit(&tempStk, NULL, stackSize);
      for (u32 i = 0; i < scopeSymb->u.f.foncArgs.count; i++){
         TypeDimensions td = getTypeDimensions(scopeSymb->u.f.foncArgs.arr[i].t);
         StackAllocAlign(&tempStk, td.size, td.align);
      }
      u32 nextInstOffset = (u64) StackAllocAlign(&tempStk, sizeof(u32), alignof(u32));
      u32ArrayAdd(&prog.instructions, nextInstOffset);
      ArenaArrayDelete(&stks, stks.count - 1);
      strToCStr(foncCStr, currentScope, currentScopeLen);
      logging("ssc", "Finished return from fonc: ", foncCStr, '\n');
   }
   | NEWKEYWORD type ALPHANUM {
      Symbol* scopeSymb = hashST(currentScope, currentScopeLen, globalScopeStr, strlen(globalScopeStr));
      u32 varNameLen = strlen($3);
      char* varName = malloc(varNameLen);
      memcpy(varName, $3, varNameLen);
      TypeDimensions td = getTypeDimensions(currentTypeID);
      u32 addressOffset = (u64) alignType(currentStk, td.align, false);
      newVar = (Symbol){
         .name = varName,
         .nameLen = varNameLen,
         .scopeSymbolIdx = scopeSymb - symbolTable,
         .type = VAR_ID,
         .u.v = {
            .typeIdx = currentTypeID.typeIdx,
            .pointerLevel = currentTypeID.pointerLevel,
            .onData = false,
            .addressOffset = addressOffset,
         }
      };
      Symbol* s2 = getSymbol(newVar.name, newVar.nameLen, currentScope, currentScopeLen);
      if (s2->name) VARIABLE_ALREADY_EXISTS_ERROR;
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, currentTypeID);

      Symbol* typeS = &symbolTable[currentTypeID.typeIdx];
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      pointerLevelCStr(typePLCStr, currentTypeID.pointerLevel);
      strToCStr(scopeCStr, currentScope, currentScopeLen);
      logging("ssssssussc", "Creating new variable, name: ", $3, ", type: ", typeCStr, typePLCStr, ", address: ", addressOffset, ", scope: ", scopeCStr, '\n');
   } valor CLOSINGPARENTHESIS {
      Symbol* s = getSymbol(newVar.name, newVar.nameLen, currentScope, currentScopeLen);
      *s = newVar;
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
      strToCStr(variableCStr, s->name, s->nameLen);
      logging("ssc", "Finished creating variable ", variableCStr, '\n');
   }
   | SETKEYWORD type variavel {
      if (currentVar->onData) CANT_SET_GLOBAL_VAR;
      ArenaArrayAdd(&stks, *currentStk);
      TypeDimensions td = getTypeDimensions(currentTypeID);
      if (currentTypeID.typeIdx != currentVar->typeIdx || currentTypeID.pointerLevel != currentVar->pointerLevel)
         WRONG_TYPE_ERROR(3);
      if (currentVar->allocatedPointer == 0){
         currentVarStkAdd = (u64) alignType(currentStk, td.align, false);
      } else {
         currentVarStkAdd = (u64) StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
         currentvOffset = (u64) alignType(currentStk, td.align, false);
      }
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, currentTypeID);

      logging("s", "Setting the last variable data\n");
   } valor CLOSINGPARENTHESIS {
      TypeDimensions td = getTypeDimensions((TypeID){ currentVar->typeIdx, currentVar->pointerLevel });
      if (currentVar->allocatedPointer == 0){
         addCommand(&prog, MOVSS_C);
         u32ArrayAdd(&prog.instructions, currentVar->address);
         u32ArrayAdd(&prog.instructions, currentVarStkAdd);
         u32ArrayAdd(&prog.instructions, td.size);
      } else {
         addCommand(&prog, ACCESSINGADDMOVSS_C);
         u32ArrayAdd(&prog.instructions, currentVarStkAdd);
         u32ArrayAdd(&prog.instructions, currentvOffset);
         u32ArrayAdd(&prog.instructions, td.size);
      }
      ArenaArrayDelete(&stks, stks.count - 1);
      VarAnalysisArrayDelete(&varsStk, varsStk.count - 1);
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
   }
   | BREAKKEYWORD {
      if (scopesBreakIdxs.count == 0) BREAK_OUTSIDE_LOOP;
      addCommand(&prog, JMPT_C);
      u32ArrayAdd(thisScopeBreakIdxs, prog.instructions.count);
      u32ArrayAdd(&prog.instructions, 0);
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
      logging("s", "break() found\n");
   }
   | FONC {
      $1[strlen($1) - 1] = '\0'; // removendo o '(' da string
      Symbol* s = getSymbolG2($1);
      if (!s->name) INVALID_NAME_ERROR(1);
      if (s->type != FONC_ID) INVALID_NAME_ERROR(2);
      if (!s->u.f.definedInstIdx && !s->u.f.primitiveFonc) FONC_UNDECLARED_ERROR;
      if (s->u.f.returns) FONC_MUSTNT_RETURN;
      ArenaArrayAdd(&stks, *currentStk);
      u32 align = (u64) alignType(currentStk, s->u.f.foncAlign, false);
      if (s->u.f.foncArgs.count > 0){
         TypeDimensions td = getTypeDimensions(s->u.f.foncArgs.arr[0].t);
         align = __max(align, (u64) alignType(currentStk, td.align, false));
      }
      FoncData fd = {
         .foncSymbol = s,
         .foncAlignedAddress = align,
      };
      FDArrayAdd(&foncDataStk, fd);
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      for (u32 i = 0; i < s->u.f.foncArgs.count; i++)
         TypeIDArrayAdd(&currentTypesExpected, s->u.f.foncArgs.arr[i].t);

      c8Array componentsCStr;
      c8ArrayNew(&componentsCStr, 256);
      componentsToCStr(&componentsCStr, s->u.f.foncArgs);
      char* componentsCStr2 = alloca(componentsCStr.count);
      for (u32 i = 0; i < componentsCStr.count; i++)
         componentsCStr2[i] = componentsCStr.arr[i];
      logging("sscss","Called fonc: ", $1, '(', componentsCStr2, ")\n");
      free(componentsCStr.arr);
   } valoresN CLOSINGPARENTHESIS {
      FoncData fd = foncDataStk.arr[foncDataStk.count - 1];
      if (fd.foncSymbol->u.f.primitiveFonc){
         addCommand(&prog, CALL_C);
         u32ArrayAdd(&prog.instructions, fd.foncSymbol->u.f.fu.callIdx);
		   u32ArrayAdd(&prog.instructions, fd.foncAlignedAddress);
      } else {
         addCommand(&prog, MOVSV_C);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(currentStk, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, prog.instructions.count + 6);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
         addCommand(&prog, UPDATESTKF_C);
         u32ArrayAdd(&prog.instructions, fd.foncAlignedAddress);
         addCommand(&prog, JMPT_C);
         u32ArrayAdd(&prog.instructions, fd.foncSymbol->u.f.fu.instIdx);
         addCommand(&prog, UPDATESTKF_C);
         u32ArrayAdd(&prog.instructions, -fd.foncAlignedAddress);
      }
      ArenaArrayDelete(&stks, stks.count - 1);
      FDArrayDelete(&foncDataStk, foncDataStk.count - 1);
      strToCStr(foncCStr, fd.foncSymbol->name, fd.foncSymbol->nameLen);
      u32ArrayAdd(&prog.expressionEndIdxs, prog.lastCommandIdx);
      logging("ssc","Finished calling fonc: ", foncCStr, '\n');
   }

processosInternos: | processoInterno processosInternos

type2: type | VOIDKEYWORD {
     currentTypeID = (TypeID){ 0, 255 };
   }

type: ALPHANUM {
      Symbol* s = getSymbolG2($1);
      if (s->name == NULL) UNKNOWN_SYMBOL_ERROR;
      if (s->type != TYPE_ID) WRONG_TYPE_ERROR(1);
      currentTypeID = (TypeID){ s - symbolTable, 0 };
   } 
   | POINTER {
      u32 pointerLevel = 0;
      u32 strLen = strlen($1);
      u32 i = strLen - 1;
      while ($1[i] == '*'){
         pointerLevel++;
         $1[i] = '\0';
         i--;
      }
      Symbol* s = getSymbolG2($1);
      if (s->name == NULL) UNKNOWN_SYMBOL_ERROR;
      if (s->type != TYPE_ID) WRONG_TYPE_ERROR(2);
      currentTypeID = (TypeID){ s - symbolTable, pointerLevel };
   }

typeAndID: type ALPHANUM {
      u32 fieldNameLen = strlen($2);
      TypeID2Array* ta = ((foncBeingFilled) ? (&currentSymbolBeingFilled->u.f.foncArgs) : (&currentSymbolBeingFilled->u.t.types));
      for(u32 i = 0; i < ta->count; i++){
         TypeID2 t = ta->arr[i];
         if (isBufferEqual(t.name, t.nameLen, $2, fieldNameLen)) INVALID_NAME_ERROR(5);
      }
      char* fieldName = malloc(fieldNameLen);
      memcpy(fieldName, $2, fieldNameLen);
      TypeID2ArrayAdd(ta, (TypeID2){ currentTypeID, fieldName, fieldNameLen });
      char* logMsg = "New field for type ";
      if (foncBeingFilled) logMsg = "New arg for fonc ";
      strToCStr(fotName, currentSymbolBeingFilled->name, currentSymbolBeingFilled->nameLen);
      Symbol* typeS = &symbolTable[currentTypeID.typeIdx];
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      pointerLevelCStr(typePLCStr, currentTypeID.pointerLevel);
      logging("ssssscss", logMsg, fotName, ": (", typeCStr, typePLCStr, ' ', $2, ")\n");
   }

typeAndIDs: typeAndID | typeAndID typeAndIDs

typeAndIDsN: | typeAndID typeAndIDsN

dataParameter: ARRAYKEYWORD INTEGER CLOSINGPARENTHESIS {
      if ($2 == 0) INVALID_VALUE_ERROR;
      if (currentTypeExpected.pointerLevel == 0) WRONG_TYPE_ERROR(4);
      TypeID arrayType = currentTypeExpected;
      arrayType.pointerLevel--;
      TypeDimensions td = getTypeDimensions(arrayType);
      u32 bufSize = td.size * $2;
      ArrayVarArrayAdd(&arrayVars, (ArrayVar){
         .varSymbol = currentSymbolBeingFilled,
         .arraySize = $2,
      });
      u32 dataAddress = DataAllocAlign(&forwardArena, bufSize, td.align) - ((void*)forwardArena.buf);
      prog.data.buf = forwardArena.buf; // Necessario para os casos em q houve resize
      prog.data.buf_len = forwardArena.buf_len;
      u32* add = DataAllocAlign(&prog.data, sizeof(u32), alignof(u32));
      *add = dataAddress;
      arrayKeywordCalled = true;
      logging("suc", "arrayCommand: Created buffer in compile time, size: ", bufSize, '\n');
      // I'm actually liking that rn data() cant create a compost type...
      // Keep it like this, you are actually going to change a lot of code in the analysis part if you change this
   } | constante

constante: constanteLiteral {
      currentTypeExpIdx++;
   } | OPENINGPARENTHESIS {
      Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
      if (!typeS->u.t.types.arr) WRONG_TYPE_ERROR(5);
      changeTypeExpectedToItsComponents(&typeS->u.t.types);
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      c8Array componentsCStr;
      c8ArrayNew(&componentsCStr, 256);
      componentsToCStr(&componentsCStr, typeS->u.t.types);
      char* componentsCStr2 = alloca(componentsCStr.count);
      for (u32 i = 0; i < componentsCStr.count; i++)
         componentsCStr2[i] = componentsCStr.arr[i];
      logging("sssss", "constantBranch: changeTypeExpectedToItsComponents, type: ", typeCStr, " -> (", componentsCStr2, ")\n");
      free(componentsCStr.arr);
   } constantes CLOSINGPARENTHESIS

constantes: constante | constante constantes

variavel2: | OPENSQBRACKETS {
      if (currentVar->pointerLevel == 0) WRONG_TYPE_ERROR(15);
      currentVar->pointerLevel--;
      TypeDimensions td = getTypeDimensions((TypeID){ currentVar->typeIdx, currentVar->pointerLevel });
      ArenaArrayAdd(&stks, *currentStk);
      u32 firstArgOffset = (u64) StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
      if (currentVar->allocatedPointer == 0){
         u8 movType = ((currentVar->onData) ? (MOVSD_C) : (MOVSS_C));
         addCommand(&prog, movType);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(currentStk, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, currentVar->address);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
      } else {
         addCommand(&prog, MOVACCESSINGADDSS_C);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(currentStk, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, firstArgOffset);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
      }
      // inserting u32type in currentTypesExpected at currentTypeExpIdx
      if (currentTypesExpected.count + 1 > currentTypesExpected.size){
         TypeIDArrayResize(&currentTypesExpected, currentTypesExpected.size * 2);
      }
      u32 howManyTypeIDsAfterCurrentIncludingIt = currentTypesExpected.count - currentTypeExpIdx;
      memcpy(&currentTypesExpected.arr[currentTypeExpIdx + 1], 
         &currentTypesExpected.arr[currentTypeExpIdx], howManyTypeIDsAfterCurrentIncludingIt * sizeof(TypeID));
      currentTypesExpected.arr[currentTypeExpIdx] = (TypeID){ u32TypeIdx, 0 };
      currentTypesExpected.count++;
      FoncData fd = { 
         .foncAlignedAddress = firstArgOffset,
         .originalAlignedAddress = td.size, // using them fields for other values
      };
      FDArrayAdd(&foncDataStk, fd);
      logging("s", "Started array access in current variable\n");
   } valor CLOSESQBRACKETS {
      FoncData fd = foncDataStk.arr[foncDataStk.count - 1];
      addCommand(&prog, MOVSV_C);
      u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(currentStk, sizeof(u32), alignof(u32)));
      u32ArrayAdd(&prog.instructions, fd.originalAlignedAddress);
      u32ArrayAdd(&prog.instructions, sizeof(u32));
      Symbol* pointerArithmeticSf = hashStrG("pointerArithmetic");
      addCommand(&prog, CALL_C);
      u32ArrayAdd(&prog.instructions, pointerArithmeticSf->u.f.fu.callIdx);
      u32ArrayAdd(&prog.instructions, fd.foncAlignedAddress);
      currentVar->allocatedPointer = 1;
      FDArrayDelete(&foncDataStk, foncDataStk.count - 1);
      currentVar->address = fd.foncAlignedAddress;
      currentVar->onData = false;
      ArenaArrayDelete(&stks, stks.count - 1);
      Symbol* typeS = &symbolTable[currentVar->typeIdx];
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      pointerLevelCStr(typePLCStr, currentVar->pointerLevel);
      logging("ssssussc", "Finished array access. Variable, type: ", typeCStr, typePLCStr, ", address: ", 
         currentVar->address, ", onData: ", boolToCStr(currentVar->onData), '\n');
   } variavel2
   | DOT ALPHANUM {
      if (currentVar->pointerLevel != 0) WRONG_TYPE_ERROR(13);
      Symbol* typeS = &symbolTable[currentVar->typeIdx];
      if (typeS->u.t.types.arr == NULL) WRONG_TYPE_ERROR(14);
      Arena typeArena;
		ArenaInit(&typeArena, NULL, UINT32_MAX);
      u32 addressOffset = 0;
      bool foundType = false;
      u32 i = 0;
      char* fieldName = $2;
      for(; i < typeS->u.t.types.count; i++){
         TypeDimensions td = getTypeDimensions(typeS->u.t.types.arr[i].t);
         addressOffset = (u64) StackAllocAlign(&typeArena, td.size, td.align);
         if (isBufferEqual(fieldName, strlen(fieldName), typeS->u.t.types.arr[i].name, typeS->u.t.types.arr[i].nameLen)){
            foundType = true;
            break;
         }
      }
      if (!foundType) UNKNOWN_SYMBOL_ERROR;
      if (currentVar->allocatedPointer == 0){ // n tem acesso de ponteiro anterior
         currentVar->address += addressOffset;
      } else if (currentVar->allocatedPointer == 1){ // tem acesso de ponteiro anterior
         Arena stkBkp = *currentStk;
         u32 firstArgOffset = (u64) StackAllocAlign(&stkBkp, sizeof(u32), alignof(u32));
         addCommand(&prog, MOVSS_C);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(&stkBkp, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, firstArgOffset);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
         addCommand(&prog, MOVSV_C);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(&stkBkp, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, addressOffset);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
         Symbol* pointerIncrementSf = hashStrG("pointerIncrement_");
         addCommand(&prog, CALL_C);
         u32ArrayAdd(&prog.instructions, pointerIncrementSf->u.f.fu.callIdx);
         u32ArrayAdd(&prog.instructions, firstArgOffset);
         currentVar->allocatedPointer = 2;
      } else { // quando vc ja tem o acesso ao ponteiro anterior e um incremento anterior
         // Soma-se diretamente no valor que esta na instrucao de incremento
         prog.instructions.arr[prog.instructions.count - 5] += addressOffset;
      }
      currentVar->typeIdx = typeS->u.t.types.arr[i].t.typeIdx;
      currentVar->pointerLevel = typeS->u.t.types.arr[i].t.pointerLevel;
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      pointerLevelCStr(typePLCStr, currentVar->pointerLevel);
      logging("ssssssussc", "Accessed variable field. Field name: ", fieldName, " , type: ", typeCStr, typePLCStr, ", address: ", 
         currentVar->address, ", onData: ", boolToCStr(currentVar->onData), '\n');
   } variavel2

variavel: ALPHANUM {
      Symbol* vs = getSymbol2($1, currentScope, currentScopeLen);
      if (vs->name == NULL) UNKNOWN_SYMBOL_ERROR;
      if (vs->type != VAR_ID) WRONG_TYPE_ERROR(12);
      VarAnalysisArrayAdd(&varsStk, (VarAnalysis){
         .address = vs->u.v.addressOffset,
         .typeIdx = vs->u.v.typeIdx,
         .pointerLevel = vs->u.v.pointerLevel,
         .onData = vs->u.v.onData,
         .allocatedPointer = 0,
      });
      Symbol* typeS = &symbolTable[currentVar->typeIdx];
      strToCStr(typeCStr, typeS->name, typeS->nameLen);
      pointerLevelCStr(typePLCStr, currentVar->pointerLevel);
      logging("ssssssussc", "Variable, name: ", $1, ", type: ", typeCStr, typePLCStr, ", address: ", currentVar->address, ", onData: ", boolToCStr(currentVar->onData), '\n');
   } variavel2

valor: AMPERSAND variavel {
      if (currentVar->onData) CANT_GET_ADDRESS_OF_GLOBAL_VAR;
      if (currentTypeExpected.pointerLevel != currentVar->pointerLevel + 1) WRONG_TYPE_ERROR(17);
      if (!currentVar->allocatedPointer){
         addCommand(&prog, MOVADDS_C);
			u32ArrayAdd(&prog.instructions, (u64) alignType(currentStk, alignof(u32), false));
			u32ArrayAdd(&prog.instructions, currentVar->address);
      }
      StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
      currentTypeExpIdx++;
      VarAnalysisArrayDelete(&varsStk, varsStk.count - 1);
      logging("s", "Filled a value with last variable data address\n");
   }
   | constanteLiteral {
      TypeDimensions td = getTypeDimensions(currentTypeExpected);
      addCommand(&prog, MOVSD_C);
      u32ArrayAdd(&prog.instructions, (u64) StackAllocAlign(currentStk, td.size, td.align));
      u32ArrayAdd(&prog.instructions, prog.data.prev_offset);
      u32ArrayAdd(&prog.instructions, td.size);
      currentTypeExpIdx++;
      logging("s", "Filled a value with a constant\n");
   }
   | variavel {
      TypeID cVType = (TypeID){ currentVar->typeIdx, currentVar->pointerLevel };
      if (!isTypeIDEqual(cVType, currentTypeExpected))
         WRONG_TYPE_ERROR(16);
      u32 movType = MOVSD_C;
      if (!currentVar->onData)
         movType = MOVSS_C;
      if (currentVar->allocatedPointer)
         movType = MOVACCESSINGADDSS_C;
      TypeDimensions td = getTypeDimensions(cVType);
      addCommand(&prog, movType);
      u32ArrayAdd(&prog.instructions, (u64) StackAllocAlign(currentStk, td.size, td.align));
      u32ArrayAdd(&prog.instructions, currentVar->address);
      u32ArrayAdd(&prog.instructions, td.size);
      currentTypeExpIdx++;
      VarAnalysisArrayDelete(&varsStk, varsStk.count - 1);
      logging("s", "Filled a value with last variable data\n");
   }
   | FONC {
      $1[strlen($1) - 1] = '\0'; // removendo o '(' da string
      Symbol* foncS = getSymbolG2($1);
      if (foncS->type != FONC_ID) INVALID_NAME_ERROR(6);
      if (!foncS->u.f.definedInstIdx && !foncS->u.f.primitiveFonc) FONC_UNDECLARED_ERROR;
      if (!foncS->u.f.returns) FONC_DOESNT_RETURN_ERROR;
      if (!isTypeIDAllowed(foncS, foncS->u.f.foncArgs.arr[0].t, currentTypeExpected)) WRONG_TYPE_ERROR(11);
      TypeDimensions td = getTypeDimensions(currentTypeExpected);
      ArenaArrayAdd(&stks, *currentStk);
      u32 currentAlignedAddress = (u64) alignType(currentStk, td.align, false);
      u32 foncAlignedAddress = (u64) alignType(currentStk, foncS->u.f.foncAlign, false);
      foncAlignedAddress = (u64) StackAllocAlign(currentStk, td.size, td.align);
      FoncData fd = { 
         .misalignSpecialCase = foncAlignedAddress != currentAlignedAddress,
         .foncSymbol = foncS,
         .originalAlignedAddress = currentAlignedAddress,
         .foncAlignedAddress = foncAlignedAddress,
      };
      FDArrayAdd(&foncDataStk, fd);
      foncS->u.f.foncArgs.arr += 1; // skip the return type
      foncS->u.f.foncArgs.count -= 1;
      changeTypeExpectedToItsComponents(&foncS->u.f.foncArgs);
      foncS->u.f.foncArgs.arr -= 1;
      foncS->u.f.foncArgs.count += 1;
      c8Array componentsCStr;
      c8ArrayNew(&componentsCStr, 256);
      componentsToCStr(&componentsCStr, foncS->u.f.foncArgs);
      char* componentsCStr2 = alloca(componentsCStr.count);
      for (u32 i = 0; i < componentsCStr.count; i++)
         componentsCStr2[i] = componentsCStr.arr[i];
      logging("sscss", "Filling a value with a fonc: ", $1, '(', componentsCStr2, ")\n");
      free(componentsCStr.arr);
   } valoresN CLOSINGPARENTHESIS {
      if (currentTypeExpIdx != currentTypesExpected.count) MISSING_ARGS_ERROR;
      FoncData fd = foncDataStk.arr[foncDataStk.count - 1];
      TypeDimensions retTypeDims = getTypeDimensions(fd.foncSymbol->u.f.foncArgs.arr[0].t);
      if (fd.foncSymbol->u.f.primitiveFonc){
         addCommand(&prog, CALL_C);
         u32ArrayAdd(&prog.instructions, fd.foncSymbol->u.f.fu.callIdx);
		   u32ArrayAdd(&prog.instructions, fd.foncAlignedAddress);
      } else {
         addCommand(&prog, MOVSV_C);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(currentStk, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, prog.instructions.count + 6);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
         addCommand(&prog, UPDATESTKF_C);
         u32ArrayAdd(&prog.instructions, fd.foncAlignedAddress);
         addCommand(&prog, JMPT_C);
         u32ArrayAdd(&prog.instructions, fd.foncSymbol->u.f.fu.instIdx);
         addCommand(&prog, UPDATESTKF_C);
         u32ArrayAdd(&prog.instructions, -fd.foncAlignedAddress);
      }
      if (fd.misalignSpecialCase){
         addCommand(&prog, MOVSS_C);
         u32ArrayAdd(&prog.instructions, fd.originalAlignedAddress);
         u32ArrayAdd(&prog.instructions, fd.foncAlignedAddress);
         u32ArrayAdd(&prog.instructions, retTypeDims.size);
      }
      ArenaArrayDelete(&stks, stks.count - 1);
      StackAllocAlign(currentStk, retTypeDims.size, retTypeDims.align);
      FDArrayDelete(&foncDataStk, foncDataStk.count - 1);
   }
   | OPENINGPARENTHESIS {
      Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
      //todo check if the type expected is equal to this type? -> test this bug
      if (!typeS->u.t.types.arr) WRONG_TYPE_ERROR(5);
      changeTypeExpectedToItsComponents(&typeS->u.t.types);
      c8Array componentsCStr;
      c8ArrayNew(&componentsCStr, 256);
      componentsToCStr(&componentsCStr, typeS->u.t.types);
      char* componentsCStr2 = alloca(componentsCStr.count);
      for (u32 i = 0; i < componentsCStr.count; i++)
         componentsCStr2[i] = componentsCStr.arr[i];
      free(componentsCStr.arr);
      logging("sss", "Filling a value with a struct opening: (", componentsCStr2, ")\n");
   } valores CLOSINGPARENTHESIS

valores: valor | valor valores

valoresN: | valor valoresN

constanteLiteral: INTEGER {
      if (currentTypeExpected.pointerLevel != 0)
         WRONG_TYPE_ERROR(6);
      if (currentTypeExpected.typeIdx == u8TypeIdx){
         if ($1 < 0) SIGNEDV_FOR_UDATA_ERROR;
         if ($1 > UINT8_MAX) VALUE_OVERFLOW_ERROR;
         u8* add = DataAllocAlign(&prog.data, sizeof(u8), alignof(u8));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssusuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == i32TypeIdx){
         if ($1 > INT32_MAX) VALUE_OVERFLOW_ERROR;
         if ($1 < INT32_MIN) VALUE_UNDERFLOW_ERROR;
         i32* add = DataAllocAlign(&prog.data, sizeof(i32), alignof(i32));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssdsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == u32TypeIdx){
         if ($1 < 0) SIGNEDV_FOR_UDATA_ERROR;
         if ($1 > UINT32_MAX) VALUE_OVERFLOW_ERROR;
         u32* add = DataAllocAlign(&prog.data, sizeof(u32), alignof(u32));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssusuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == i64TypeIdx){
         i64* add = DataAllocAlign(&prog.data, sizeof(i64), alignof(i64));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("ssslsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == u64TypeIdx){
         if ($1 < 0) SIGNEDV_FOR_UDATA_ERROR;
         u64* add = DataAllocAlign(&prog.data, sizeof(u64), alignof(u64));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssgsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == f32TypeIdx){
         f32* add = DataAllocAlign(&prog.data, sizeof(f32), alignof(f32));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssfsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == f64TypeIdx){
         f64* add = DataAllocAlign(&prog.data, sizeof(f64), alignof(f64));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssfsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else WRONG_TYPE_ERROR(6);
   }
   | REAL {
      if (currentTypeExpected.pointerLevel != 0)
         WRONG_TYPE_ERROR(6);
      if (currentTypeExpected.typeIdx == f32TypeIdx){
         f32* add = DataAllocAlign(&prog.data, sizeof(f32), alignof(f32));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssfsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else if (currentTypeExpected.typeIdx == f64TypeIdx){
         f64* add = DataAllocAlign(&prog.data, sizeof(f64), alignof(f64));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("sssfsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else WRONG_TYPE_ERROR(7);
   }
   | CHARACTER {
      if (currentTypeExpected.pointerLevel != 0)
         WRONG_TYPE_ERROR(6);
      if (currentTypeExpected.typeIdx == u8TypeIdx){
         u8* add = DataAllocAlign(&prog.data, sizeof(u8), alignof(u8));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = $1;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         logging("ssscsuc", logMsgDt, typeCstr, logMsgDt2, $1, logMsgDt3, address, '\n');
      } else WRONG_TYPE_ERROR(8);
   }
   | STRING {
      if (currentTypeExpected.typeIdx == u8TypeIdx && currentTypeExpected.pointerLevel == 1){
         char* str = $1 + 1; // pulando o caractere '"'
         u32 strLen = strlen(str) - 1;
         str[strLen] = '\0'; // pulando o ultimo caractere '"'
         Arena* stringArena = ((fillingDataKeyword) ? (&forwardArena) : (&prog.data));
         u32 strAddress = alignType(stringArena, alignof(u8), true) - stringArena->buf;
         char* p = str, *temp;
         while (*p != '\0'){
            u8* c = DataAllocAlign(stringArena, sizeof(u8), alignof(u8));
            *c = parseChar(p, &temp);
            p = temp;
         }
         if (fillingDataKeyword){
            prog.data.buf = forwardArena.buf; // Necessario para os casos em q houve resize
            prog.data.buf_len = forwardArena.buf_len;
         }
         u32* add = DataAllocAlign(&prog.data, sizeof(u32), alignof(u32));
         u32 address = ((u8*)add) - prog.data.buf;
         *add = strAddress;
         Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
         strToCStr(typeCstr, typeS->name, typeS->nameLen);
         pointerLevelCStr(typePLCStr, currentTypeExpected.pointerLevel);
         logging("sssscscsusuc", logMsgDt, typeCstr, typePLCStr, logMsgDt2, '"', str, '"', 
            ", contentAddress: ", strAddress, ", pointerAddress: ", address, '\n');
         free($1);
      } else WRONG_TYPE_ERROR(9);
   }
	;

%%