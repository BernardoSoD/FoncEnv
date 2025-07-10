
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

extern void yyerror(const char *msg);
extern Symbol symbolTable[];
extern Fonc foncs[];
extern u8* memory;
extern void raiseDestruction(void* stk, char* errorMsg);
extern const u32 primitiveTypesQnt;
extern PrimitiveType primitives[];
extern int yylex();
extern int yyparse();
extern FILE *yyin;

extern int yylineno;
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

ArrayDecl(ArenaArray, Arena)
ArrayDecl(TypeIDArray, TypeID)
ArrayDecl(FDArray, FoncData)
ArrayDecl(u32Matrix, u32Array)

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
VarAnalysis currentVar;
u32 currentFoncNextInstAdd;
u32 currentVarStkAdd;
u32 currentvOffset;
u32Array instIdxs;
u32Matrix scopesBreakIdxs;
#define thisScopeBreakIdxs (&scopesBreakIdxs.arr[scopesBreakIdxs.count - 1])
TypeID currentTypeID;

#define UNKNOWN_SYMBOL_ERROR { yyerror("Unknown Symbol"); YYABORT; }
#define WRONG_TYPE_ERROR(num) { printf("Wrong type: %d ", num); yyerror(""); YYABORT; }
#define SIGNEDV_FOR_UDATA_ERROR { yyerror("Signed value for Unsigned Data"); YYABORT; }
#define VALUE_OVERFLOW_ERROR { yyerror("Value overflow"); YYABORT; }
#define VALUE_UNDERFLOW_ERROR { yyerror("Value underflow"); YYABORT; }
#define INVALID_VALUE_ERROR { yyerror("Invalid value"); YYABORT; }
#define FONC_DOESNT_RETURN_ERROR { yyerror("Function doesnt return"); YYABORT; }
#define FONC_UNDECLARED_ERROR { yyerror("Function isnt declared"); YYABORT; }
#define FONC_MUSTNT_RETURN { yyerror("Function must not return"); YYABORT; }
#define FONC_ALREADY_DECLARED_ERROR { yyerror("Function previously declared"); YYABORT; }
#define INVALID_NAME_ERROR(num) { printf("Invalid name: %d ", num); yyerror(""); YYABORT; }
#define ENTRYPOINT_ERROR { yyerror("Error: There's already another entrypoint in the program"); YYABORT; }
#define VARIABLE_ALREADY_EXISTS_ERROR { yyerror("Variable already exists"); YYABORT; }
#define CANT_SET_GLOBAL_VAR { yyerror("Cant set global var"); YYABORT; }
#define CANT_GET_ADDRESS_OF_GLOBAL_VAR { yyerror("Cant get address of global var"); YYABORT; }
#define MAIN_CANT_RETURN { yyerror("main cant return"); YYABORT; }
#define BREAK_OUTSIDE_LOOP { yyerror("break outside loop"); YYABORT; }

void addCommand(Program* p, u32 command);
bool isTypeIDEqual(TypeID x, TypeID y);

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

%}

%token INTEGER REAL ALPHANUM FONC POINTER STRING CHARACTER OPENINGPARENTHESIS CLOSINGPARENTHESIS OPENBRACKETS
%token CLOSEBRACKETS DATAKEYWORD NEWKEYWORD SETKEYWORD FONCKEYWORD TYPEKEYWORD MAINKEYWORD RETKEYWORD
%token IFKEYWORD WHILEKEYWORD AMPERSAND OPENSQBRACKETS CLOSESQBRACKETS ARRAYKEYWORD DOT VOIDKEYWORD
%token BREAKKEYWORD COMMA

%define parse.error detailed
%locations
%type <name> STRING FONC ALPHANUM POINTER
%type <number> INTEGER
%type <real> REAL
%type <character> CHARACTER

%union{
	char name[256];
   signed long long number;
	double real;
	char character;
}
%start programa

%locations

%%

programa: {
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
      TypeIDArrayNew(&currentTypesExpected, 64);
      FDArrayNew(&foncDataStk, 64);
	}
	processos {
      alignType(&prog.data, 4, true);
      alignType(&prog.data, 8, true);
      alignType(&prog.data, 16, true); // Caso depois exista algum tipo que necessite de 16 pra alinhar
      u8* zeroBuf = alloca(stackSize);
      memset(zeroBuf, 0, stackSize);
      if (!prog.foundMain) prog.instEntryPoint = UINT32_MAX;
      saveProgFile("codigoSaida.prog", prog.data.buf, prog.data.curr_offset, NULL, 0, zeroBuf, stackSize, prog.instEntryPoint, 
         prog.instructions.count, prog.instructions.arr, &prog.startBlockIdxs, &prog.endBlockIdxs, &prog.expressionEndIdxs);
      YYACCEPT;
   }

processos: | processo processos

processo: DATAKEYWORD type ALPHANUM {
      //todo ENUMKEYWORD? UNIONKEYWORD? elif?
      TypeDimensions td = getTypeDimensions(currentTypeID);
      u32 addressOffset = alignType(&prog.data, td.align, true) - prog.data.buf;
      forwardArena = prog.data;
      DataAllocAlign(&forwardArena, td.size, td.align);
      prog.data.buf = forwardArena.buf; // Necessario para os casos em q houve resize
      prog.data.buf_len = forwardArena.buf_len;
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, currentTypeID);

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
   } dataParameter CLOSINGPARENTHESIS {
      prog.data.curr_offset = forwardArena.curr_offset;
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
   } typeAndIDs CLOSINGPARENTHESIS {
      Arena typeArena;
		ArenaInit(&typeArena, NULL, UINT32_MAX);
      Type* ty = &currentSymbolBeingFilled->u.t;
      for(u32 i = 0; i < ty->types.count; i++){
         TypeID t = ty->types.arr[i].t;
         TypeDimensions td = getTypeDimensions(t);
         StackAllocAlign(&typeArena, td.size, td.align);
         if (ty->td.align < td.align) ty->td.align = td.align;
      }
      // Fix to have the struct sized correctly for cases when we allocate them sequentially
		ty->td.size = alignForward(typeArena.curr_offset, ty->td.align);
   }
   | FONCKEYWORD type2 ALPHANUM{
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
   } typeAndIDsN CLOSINGPARENTHESIS {
      if (currentSymbolBeingFilled->u.f.definedInstIdx) FONC_ALREADY_DECLARED_ERROR;
      u32 foncSymbolIdx = currentSymbolBeingFilled - symbolTable;
      u32 align = 0;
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
      }
      currentFoncNextInstAdd = (u64) StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
      currentSymbolBeingFilled->u.f.foncAlign = align;
      currentSymbolBeingFilled->u.f.fu.instIdx = prog.instructions.count;
	   currentSymbolBeingFilled->u.f.definedInstIdx = true;
      //todo foncMustReturn? assurance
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
   } processosInternos CLOSEBRACKETS {
      ArenaArrayDelete(&stks, stks.count - 1);
   }

processoInterno: WHILEKEYWORD {
      ArenaArrayAdd(&stks, *currentStk);
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, (TypeID){ u8TypeIdx, 0 });
      currentvOffset = (u64) alignType(currentStk, alignof(u8), false);
      u32ArrayAdd(&instIdxs, prog.instructions.count);
   } valor CLOSINGPARENTHESIS {
      addCommand(&prog, JMP2S_C);
		u32ArrayAdd(&prog.instructions, currentvOffset);
      u32ArrayAdd(&instIdxs, prog.instructions.count);
      u32ArrayAdd(&prog.instructions, 0);
      u32Array breakIdxs;
      u32ArrayNew(&breakIdxs, 8);
      u32MatrixAdd(&scopesBreakIdxs, breakIdxs);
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
   }
   | IFKEYWORD {
      ArenaArrayAdd(&stks, *currentStk);
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, (TypeID){ u8TypeIdx, 0 });
      currentvOffset = (u64) alignType(currentStk, alignof(u8), false);
   } valor CLOSINGPARENTHESIS {
      addCommand(&prog, JMP2S_C);
      u32ArrayAdd(&prog.instructions, currentvOffset);
      u32ArrayAdd(&instIdxs, prog.instructions.count);
      u32ArrayAdd(&prog.instructions, 0);
   } OPENBRACKETS processosInternos CLOSEBRACKETS {
      prog.instructions.arr[instIdxs.arr[instIdxs.count - 1]] = prog.instructions.count;
      u32ArrayDelete(&instIdxs, instIdxs.count - 1);
      ArenaArrayDelete(&stks, stks.count - 1);
   }
   | RETKEYWORD {
      Symbol* scopeSymb = hashST(currentScope, currentScopeLen, globalScopeStr, strlen(globalScopeStr));
      if (scopeSymb == mainScopeSymb) MAIN_CANT_RETURN;
      ArenaArrayAdd(&stks, *currentStk);
      if (scopeSymb->u.f.returns){
         TypeID rtype = scopeSymb->u.f.foncArgs.arr[0].t;
         TypeDimensions td = getTypeDimensions(rtype);
         currentVarStkAdd = (u64) alignType(currentStk, td.align, false);
         currentTypeExpIdx = 0;
         currentTypesExpected.count = 0;
         TypeIDArrayAdd(&currentTypesExpected, rtype);
      }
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
   } valor CLOSINGPARENTHESIS {
      Symbol* s = getSymbol(newVar.name, newVar.nameLen, currentScope, currentScopeLen);
      *s = newVar;
   }
   | SETKEYWORD type variavel {
      if (currentVar.onData) CANT_SET_GLOBAL_VAR;
      ArenaArrayAdd(&stks, *currentStk);
      TypeDimensions td = getTypeDimensions(currentTypeID);
      if (currentVar.allocatedPointer == 0){
         currentVarStkAdd = (u64) alignType(currentStk, td.align, false);
      } else {
         Arena stkBkp = *currentStk;
         currentVarStkAdd = (u64) StackAllocAlign(&stkBkp, sizeof(u32), alignof(u32));
         currentvOffset = (u64) alignType(currentStk, td.align, false);
      }
      currentTypeExpIdx = 0;
      currentTypesExpected.count = 0;
      TypeIDArrayAdd(&currentTypesExpected, currentTypeID);
   } valor CLOSINGPARENTHESIS {
      TypeDimensions td = getTypeDimensions((TypeID){ currentVar.typeIdx, currentVar.pointerLevel });
      if (currentVar.allocatedPointer == 0){
         addCommand(&prog, MOVSS_C);
         u32ArrayAdd(&prog.instructions, currentVar.address);
         u32ArrayAdd(&prog.instructions, currentVarStkAdd);
         u32ArrayAdd(&prog.instructions, td.size);
      } else {
         addCommand(&prog, ACCESSINGADDMOVSS_C);
         u32ArrayAdd(&prog.instructions, currentVarStkAdd);
         u32ArrayAdd(&prog.instructions, currentvOffset);
         u32ArrayAdd(&prog.instructions, td.size);
      }
      ArenaArrayDelete(&stks, stks.count - 1);
   }
   | BREAKKEYWORD {
      if (scopesBreakIdxs.count == 0) BREAK_OUTSIDE_LOOP;
      addCommand(&prog, JMPT_C);
      u32ArrayAdd(thisScopeBreakIdxs, prog.instructions.count);
      u32ArrayAdd(&prog.instructions, 0);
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
      if (s->type != TYPE_ID) WRONG_TYPE_ERROR(1);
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
   }

typeAndIDs: typeAndID | typeAndID typeAndIDs

typeAndIDsN: | typeAndID typeAndIDsN

dataParameter: ARRAYKEYWORD INTEGER CLOSINGPARENTHESIS {
      if ($2 == 0) INVALID_VALUE_ERROR;
      if (currentTypeExpected.pointerLevel == 0) WRONG_TYPE_ERROR(4);
      TypeID arrayType = currentTypeExpected;
      arrayType.pointerLevel--;
      TypeDimensions td = getTypeDimensions(arrayType);
      u32 dataAddress = DataAllocAlign(&forwardArena, td.size * $2, td.align) - ((void*)forwardArena.buf);
      prog.data.buf = forwardArena.buf; // Necessario para os casos em q houve resize
      prog.data.buf_len = forwardArena.buf_len;
      u32* add = DataAllocAlign(&prog.data, sizeof(u32), alignof(u32));
      *add = dataAddress; //todo n testei se esse dataAddress ta correto msm
   } | constante

constante: constanteLiteral {
      currentTypeExpIdx++;
   } | OPENINGPARENTHESIS {
      Symbol* typeS = &symbolTable[currentTypeExpected.typeIdx];
      if (!typeS->u.t.types.arr) WRONG_TYPE_ERROR(5);
      changeTypeExpectedToItsComponents(&typeS->u.t.types);
   } constantes CLOSINGPARENTHESIS

constantes: constante | constante constantes

variavel2: | OPENSQBRACKETS {
      if (currentVar.pointerLevel == 0) WRONG_TYPE_ERROR(15);
      currentVar.pointerLevel--;
      TypeDimensions td = getTypeDimensions((TypeID){ currentVar.typeIdx, currentVar.pointerLevel });
      ArenaArrayAdd(&stks, *currentStk);
      u32 firstArgOffset = (u64) StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
      if (currentVar.allocatedPointer == 0){
         u8 movType = ((currentVar.onData) ? (MOVSD_C) : (MOVSS_C));
         addCommand(&prog, movType);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(currentStk, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, currentVar.address);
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
         .originalAlignedAddress = td.size, // using the field for other values
      };
      FDArrayAdd(&foncDataStk, fd);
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
      currentVar.allocatedPointer = 1;
      FDArrayDelete(&foncDataStk, foncDataStk.count - 1);
      currentVar.address = fd.foncAlignedAddress;
      currentVar.onData = false;
      ArenaArrayDelete(&stks, stks.count - 1);
   } variavel2
   | DOT ALPHANUM {
      if (currentVar.pointerLevel != 0) WRONG_TYPE_ERROR(13);
      Symbol* typeS = &symbolTable[currentVar.typeIdx];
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
      if (currentVar.allocatedPointer == 0){ // n tem acesso de ponteiro anterior
         currentVar.address += addressOffset;
      } else if (currentVar.allocatedPointer == 1){ // tem acesso de ponteiro anterior
         Arena stkBkp = *currentStk;
         u32 firstArgOffset = (u64) StackAllocAlign(&stkBkp, sizeof(u32), alignof(u32));
         addCommand(&prog, MOVSV_C);
         u32ArrayAdd(&prog.instructions, (u64)StackAllocAlign(&stkBkp, sizeof(u32), alignof(u32)));
         u32ArrayAdd(&prog.instructions, addressOffset);
         u32ArrayAdd(&prog.instructions, sizeof(u32));
         Symbol* pointerIncrementSf = hashStrG("pointerIncrement_");
         addCommand(&prog, CALL_C);
         u32ArrayAdd(&prog.instructions, pointerIncrementSf->u.f.fu.callIdx);
         u32ArrayAdd(&prog.instructions, firstArgOffset);
         currentVar.allocatedPointer = 2;
      } else { // quando vc ja tem o acesso ao ponteiro anterior e um incremento anterior
         // Somando diretamente no valor que esta na instrucao de incremento
         prog.instructions.arr[prog.instructions.count - 5] += addressOffset;
      }
      currentVar.typeIdx = typeS->u.t.types.arr[i].t.typeIdx;
      currentVar.pointerLevel = typeS->u.t.types.arr[i].t.pointerLevel;
   } variavel2

variavel: ALPHANUM {
      Symbol* vs = getSymbol2($1, currentScope, currentScopeLen);
      if (vs->name == NULL) UNKNOWN_SYMBOL_ERROR;
      if (vs->type != VAR_ID) WRONG_TYPE_ERROR(12);
      currentVar = (VarAnalysis){
         .address = vs->u.v.addressOffset,
         .typeIdx = vs->u.v.typeIdx,
         .pointerLevel = vs->u.v.pointerLevel,
         .onData = vs->u.v.onData,
         .allocatedPointer = 0,
      };
   } variavel2

valor: AMPERSAND variavel {
      if (currentVar.onData) CANT_GET_ADDRESS_OF_GLOBAL_VAR;
      if (currentTypeExpected.pointerLevel == 0) WRONG_TYPE_ERROR(17);
      if (!currentVar.allocatedPointer){
         addCommand(&prog, MOVADDS_C);
			u32ArrayAdd(&prog.instructions, (u64) alignType(currentStk, alignof(u32), false));
			u32ArrayAdd(&prog.instructions, currentVar.address);
      }
      StackAllocAlign(currentStk, sizeof(u32), alignof(u32));
      currentTypeExpIdx++;
   }
   | constanteLiteral {
      TypeDimensions td = getTypeDimensions(currentTypeExpected);
      addCommand(&prog, MOVSD_C);
      u32ArrayAdd(&prog.instructions, (u64) StackAllocAlign(currentStk, td.size, td.align));
      u32ArrayAdd(&prog.instructions, prog.data.prev_offset);
      u32ArrayAdd(&prog.instructions, td.size);
      currentTypeExpIdx++;
   }
   | variavel {
      if ((currentVar.typeIdx != currentTypeExpected.typeIdx || currentVar.pointerLevel != currentTypeExpected.pointerLevel)
            && (currentVar.pointerLevel == 0 || currentTypeExpected.pointerLevel == 0)){
         WRONG_TYPE_ERROR(16);
      }
      if (currentVar.typeIdx != currentTypeExpected.typeIdx || currentVar.pointerLevel != currentTypeExpected.pointerLevel){
         fprintf(stderr, "implicit casting in line %d, column %d\n", yylineno, column);
      }
      u32 movType = MOVSD_C;
      if (!currentVar.onData)
         movType = MOVSS_C;
      if (currentVar.allocatedPointer)
         movType = MOVACCESSINGADDSS_C;
      TypeDimensions td = getTypeDimensions((TypeID){ currentVar.typeIdx, currentVar.pointerLevel });
      addCommand(&prog, movType);
      u32ArrayAdd(&prog.instructions, (u64) StackAllocAlign(currentStk, td.size, td.align));
      u32ArrayAdd(&prog.instructions, currentVar.address);
      u32ArrayAdd(&prog.instructions, td.size);
      currentTypeExpIdx++;
   }
   | FONC {
      $1[strlen($1) - 1] = '\0'; // removendo o '(' da string
      Symbol* foncS = getSymbolG2($1);
      if (foncS->type != FONC_ID) INVALID_NAME_ERROR(6);
      if (!foncS->u.f.definedInstIdx && !foncS->u.f.primitiveFonc) FONC_UNDECLARED_ERROR;
      if (!foncS->u.f.returns) FONC_DOESNT_RETURN_ERROR;
      if (!isTypeIDEqual(foncS->u.f.foncArgs.arr[0].t, currentTypeExpected)) WRONG_TYPE_ERROR(11);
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
      foncS->u.f.foncArgs.arr += 1; // skip the return type //todo TESTAR ISSO
      foncS->u.f.foncArgs.count -= 1;
      changeTypeExpectedToItsComponents(&foncS->u.f.foncArgs);
      foncS->u.f.foncArgs.arr -= 1;
      foncS->u.f.foncArgs.count += 1;
   } valoresN CLOSINGPARENTHESIS {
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
      if (!typeS->u.t.types.arr) WRONG_TYPE_ERROR(5);
      changeTypeExpectedToItsComponents(&typeS->u.t.types);
   } valores CLOSINGPARENTHESIS

valores: valor | valor valores

valoresN: | valor valoresN

constanteLiteral: INTEGER {
      if (currentTypeExpected.typeIdx == u8TypeIdx){
         if ($1 < 0) SIGNEDV_FOR_UDATA_ERROR;
         if ($1 > UINT8_MAX) VALUE_OVERFLOW_ERROR;
         u8* add = DataAllocAlign(&prog.data, sizeof(u8), alignof(u8));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == i32TypeIdx){
         if ($1 > INT32_MAX) VALUE_OVERFLOW_ERROR;
         if ($1 < INT32_MIN) VALUE_UNDERFLOW_ERROR;
         i32* add = DataAllocAlign(&prog.data, sizeof(i32), alignof(i32));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == u32TypeIdx){
         if ($1 < 0) SIGNEDV_FOR_UDATA_ERROR;
         if ($1 > UINT32_MAX) VALUE_OVERFLOW_ERROR;
         u32* add = DataAllocAlign(&prog.data, sizeof(u32), alignof(u32));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == i64TypeIdx){
         i64* add = DataAllocAlign(&prog.data, sizeof(i64), alignof(i64));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == u64TypeIdx){
         if ($1 < 0) SIGNEDV_FOR_UDATA_ERROR;
         u64* add = DataAllocAlign(&prog.data, sizeof(u64), alignof(u64));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == f32TypeIdx){
         f32* add = DataAllocAlign(&prog.data, sizeof(f32), alignof(f32));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == f64TypeIdx){
         f64* add = DataAllocAlign(&prog.data, sizeof(f64), alignof(f64));
         *add = $1;
      } else WRONG_TYPE_ERROR(6);
   }
   | REAL {
      if (currentTypeExpected.typeIdx == f32TypeIdx){
         f32* add = DataAllocAlign(&prog.data, sizeof(f32), alignof(f32));
         *add = $1;
      } else if (currentTypeExpected.typeIdx == f64TypeIdx){
         f64* add = DataAllocAlign(&prog.data, sizeof(f64), alignof(f64));
         *add = $1;
      } else WRONG_TYPE_ERROR(7);
   }
   | CHARACTER {
      if (currentTypeExpected.typeIdx == u8TypeIdx){
         u8* add = DataAllocAlign(&prog.data, sizeof(u8), alignof(u8));
         *add = $1;
      } else WRONG_TYPE_ERROR(8);
   }
   | STRING {
      if (currentTypeExpected.typeIdx == u8TypeIdx && currentTypeExpected.pointerLevel == 1){
         char* str = $1 + 1; // pulando o caractere '"'
         u32 strLen = strlen(str) - 1; // pulando o ultimo caractere '"'
         u32 strAddress = alignType(&prog.data, alignof(u8), true) - prog.data.buf;
         char* p = str, *temp;
         for (u32 i = 0; i < strLen; i++){
            u8* c = DataAllocAlign(&forwardArena, sizeof(u8), alignof(u8));
            *c = parseChar(p, &temp);
            p = temp;
         }
         prog.data.buf = forwardArena.buf; // Necessario para os casos em q houve resize
         prog.data.buf_len = forwardArena.buf_len;
         u32* add = DataAllocAlign(&prog.data, sizeof(u32), alignof(u32));
         *add = strAddress; //todo n testei se esse strAddress ta correto msm
      } else WRONG_TYPE_ERROR(9);
   }
	;

%%

void addCommand(Program* p, u32 command){
	p->lastCommandIdx = p->instructions.count;
	u32ArrayAdd(&p->instructions, command);
	p->commandCount++;
}

bool isTypeIDEqual(TypeID x, TypeID y){
   return (x.typeIdx == y.typeIdx && x.pointerLevel == y.pointerLevel);
}

void yyerror(const char *msg) {
    fprintf(stderr, "error: %s in line %d, column %d\n", msg, yylineno, column);
}

ArrayImpl(ArenaArray, Arena)
ArrayImpl(TypeIDArray, TypeID)
ArrayImpl(FDArray, FoncData)
ArrayImpl(u32Matrix, u32Array)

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
   int r = yyparse();
   for (int i = 2; i < argc; i++){
      char* arg = argv[i];
      int arglen = strlen(arg);
      if (arglen == 2){
         if (arg[0] == '-' && arg[1] == 's')
            printSymbolTable(prog.data.buf, false);
         else if (arg[0] == '-' && arg[1] == 'S')
            printSymbolTable(prog.data.buf, true);
         else if (arg[0] == '-' && arg[1] == 'd')
            printInstructions(prog.instEntryPoint, prog.instructions.count, prog.instructions.arr);
         else 
            printf("Command not understood: %s\n", arg);
      }
   }
   if (r == 0)
      interpret("codigoSaida.prog");
   return r;
}
