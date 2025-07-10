#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H
#include "sodUtils.h"
#include "lexer.h"
#include <stdbool.h>
#include <stdalign.h>
typedef void(*Fonc)(void*);
typedef bool(*FoncLexer)(void*, Lexer*);
typedef struct TypeDimensions{ u32 size, align; }TypeDimensions;
typedef struct PrimitiveType{ Fonc printFonc; FoncLexer fillFonc; char* name; TypeDimensions td; }PrimitiveType;
typedef enum SymbolType{ VAR_ID, FONC_ID, TYPE_ID, }SymbolType;
typedef struct TypeID{ u32 typeIdx; u8 pointerLevel; }TypeID;
typedef struct TypeID2{ TypeID t; char* name; u32 nameLen; }TypeID2;
typedef struct Var{
	bool onData;
	u8 pointerLevel; u32 typeIdx; // TypeID struct basically
	u32 addressOffset;
}Var;
ArrayDecl(TypeID2Array, TypeID2)
typedef struct Type{ TypeDimensions td; bool isUnion; TypeID2Array types; }Type;
typedef struct FoncInfo{
	TypeID2Array foncArgs;
	bool returns; 		 // If True, the first arg is actually the return type
	bool primitiveFonc;  // If True, sets the index for calling the fonc in the interpreter,
						 	// otherwise is an index of a instruction to jmp to
	bool definedInstIdx; // Has only meaning if primitiveFonc is false. Means we have set the instIdx,
						 	// otherwise if this fonc is called an error is thrown
	bool computable;
	u32 foncAlign;
	union { u32 callIdx; u32 instIdx; }fu;
	u32 lastRetInstIdx;
}FoncInfo;
typedef struct Symbol{
	char* name;
	u32 nameLen;
	u32 scopeSymbolIdx;
	SymbolType type;
	union{ Var v; FoncInfo f; Type t; }u;
}Symbol;
typedef struct VarIDForInfo{
	Symbol* varSymbol;
	u32Array idxs;
}VarIDForInfo;
typedef struct VarInfo{ 
	VarIDForInfo vID;
	u32 arraySize; 
}VarInfo;
#define symbolTableSize (20000)
#define varInfoTableSize (1024 * 64)
#define arg0Str "arg0"
#define arg1Str "arg1"
#define arg2Str "arg2"
#define arg3Str "arg3"
#define arg4Str "arg4"
#define arg5Str "arg5"
#define arg6Str "arg6"
#define arg7Str "arg7"
#define arg8Str "arg8"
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
#define continueStr "continue"
#define doNothingStr "doNothing"
VarInfo* hashVI(VarIDForInfo* vID);
Symbol* hashST(void* str, u32 len, void* strScope, u32 len2);
Symbol* hashStrG(char* str);
bool isBufferEqual(void* buf1, u32 len1, void* buf2, u32 len2);
Symbol* getSymbol(char* name, u32 nameLen, void* scopeName, u32 len);
Symbol* getSymbol2(char* name, void* scopeName, u32 len);
Symbol* getSymbolG(char* name, u32 nameLen);
Symbol* getSymbolG2(char* name);
void printNonPrimitiveFoncs();
void printSymbolTable(u8* memory, bool printPrimitivesFoncs);
void initPrimitiveTypesSymbols();
Symbol* foncSymbolRegister(char* foncName, bool primitiveFonc, bool returns);
TypeDimensions getTypeDimensions(TypeID t);
void hashingInit();
void printVarInfos();
#endif