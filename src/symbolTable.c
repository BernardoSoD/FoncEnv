#include <stdint.h>
#include <stdio.h>
#include <xxh3.h>
#include "sodUtils.h"
#include "symbolTable.h"
#include "lexer.h"
#include "arena.h"
ArrayImpl(TypeID2Array, TypeID2)
Symbol symbolTable[symbolTableSize] = { 0 };
VarInfo varInfos[varInfoTableSize] = { 0 };
c8Array strBuffer = { 0 };
void hashingInit(){
	if(!strBuffer.arr) c8ArrayNew(&strBuffer, 1024);
	else strBuffer.count = 0;
}
VarInfo* hashVI(VarIDForInfo* vID){
	strBuffer.count = 0;
	for (u32 i = 0; i < vID->varSymbol->nameLen; i++) c8ArrayAdd(&strBuffer, vID->varSymbol->name[i]);
	for (u32 i = 0; i < vID->idxs.count; i++){
		i32 length = snprintf(NULL, 0, "%u!", vID->idxs.arr[i]);
		c8* intStr = alloca(length);
		sprintf(intStr, "%u", vID->idxs.arr[i]);
		for (u32 j = 0; j < length; j++) c8ArrayAdd(&strBuffer, intStr[j]);
	}
	VarInfo* v = &varInfos[XXH3_64bits(strBuffer.arr, strBuffer.count) % varInfoTableSize];
	if (v->vID.varSymbol){
		if (!isBufferEqual(v->vID.varSymbol->name, v->vID.varSymbol->nameLen, vID->varSymbol->name, vID->varSymbol->nameLen))
			RaiseError("ColisaumVI1");
		if (v->vID.idxs.count != vID->idxs.count) RaiseError("ColisaumVI2");
		for (u32 i = 0; i < v->vID.idxs.count; i++)
			if (v->vID.idxs.arr[i] != vID->idxs.arr[i]) RaiseError("ColisaumVI3");
	}
	return v;
}
Symbol* hashST(void* str, u32 len, void* strScope, u32 len2){
	strBuffer.count = 0;
	for (u32 i = 0; i < len2; i++) c8ArrayAdd(&strBuffer, ((char*)strScope)[i]);
	for (u32 i = 0; i < len; i++) c8ArrayAdd(&strBuffer, ((char*)str)[i]);
	u32 symbolIdx = XXH3_64bits(strBuffer.arr, strBuffer.count) % symbolTableSize;
	Symbol* s = &symbolTable[symbolIdx];
	Symbol* scopeSymbol = &symbolTable[s->scopeSymbolIdx];
	// Enqnt nao achar um vazio ou igual (ou seja, enqnt estiver achando um diferente)
	u32 counter = 0;
	while(s->name && (!isBufferEqual(s->name, s->nameLen, str, len) || !isBufferEqual(scopeSymbol->name, scopeSymbol->nameLen, strScope, len2))){
		counter++;
		symbolIdx = (symbolIdx + 1) % symbolTableSize;
		s = &symbolTable[symbolIdx];
		scopeSymbol = &symbolTable[s->scopeSymbolIdx];
		if(counter >= symbolTableSize){
			RaiseError("Hash passed through all symbols and didnt find the right one or space for a new one");
		}
	}
	return s;
}
Symbol* hashStrG(char* str){ return hashST(str, strlen(str), globalScopeStr, strlen(globalScopeStr)); }
Symbol* getSymbol(char* name, u32 nameLen, void* scopeName, u32 len){
	Symbol* s = hashST(name, nameLen, scopeName, len);
	Symbol* s2 = hashST(name, nameLen, globalScopeStr, strlen(globalScopeStr));
	if (s2->name) s = s2;
	// Sim, caso o simbolo foi definido no global n teremos o msm nome num escopo local. 
	// Simplesmente acho q esse comportamento de outras linguagens causa mais confusao do que eh util para o programador.
	return s;
}
Symbol* getSymbol2(char* name, void* scopeName, u32 len){ return getSymbol(name, strlen(name), scopeName, len); }
Symbol* foncSymbolRegister(char* foncName, bool primitiveFonc, bool returns){
    Symbol* s = hashStrG(foncName);
	Symbol new = {
		.name = foncName,
		.nameLen = strlen(foncName),
		.scopeSymbolIdx = hashST(globalScopeStr, strlen(globalScopeStr), globalScopeStr, strlen(globalScopeStr)) - symbolTable,
		.type = FONC_ID,
		.u.f = {
			.returns = returns,
			.primitiveFonc = primitiveFonc,
		},
	};
    *s = new;
    return s;
}
Symbol* getSymbolG(char* name, u32 nameLen){ return getSymbol(name, nameLen, globalScopeStr, strlen(globalScopeStr)); }
Symbol* getSymbolG2(char* name){ return getSymbolG(name, strlen(name)); }
void printSymbolName(Symbol* s){ for (u32 j = 0; j < s->nameLen; j++) putchar(s->name[j]); }
void printSymbolNameWithSpaces(Symbol* s, u32 spaces){
	printSymbolName(s);
	for (u32 j = s->nameLen; j < spaces; j++) putchar(' ');
}
void printPointerNameWithSpaces(Symbol* varS, u32 spaces){
	Symbol* type = &symbolTable[varS->u.v.typeIdx];
	printSymbolName(type);
	for (u32 j = 0; j < varS->u.v.pointerLevel; j++) putchar('*');
	for (u32 j = type->nameLen + varS->u.v.pointerLevel; j < spaces; j++) putchar(' ');
}
#define typeSpaces (6)
#define varSpaces (20)
#define scopeSpaces (20)
#define foncSpaces (20)
#define varInfoSpaces (30)
#define printTypeValue(type, pattern) \
	void type##PrintWithSpaces(type* add){ printf(pattern, *add); }
printTypeValue(u8, "%hhu")
printTypeValue(i32, "%d")
printTypeValue(u32, "%u")
printTypeValue(i64, "%lld")
printTypeValue(u64, "%llu")
printTypeValue(f32, "%f")
printTypeValue(f64, "%lf")
//todo remove "fillTypeValueFromLexer"s?
#define fillTypeValueFromLexer(type, att, condition) \
	bool type##Fill(void* a, Lexer* l){ if(!(condition)){ return false; } type* add = a; *add = l->lastTkn.u.att; return true; }
#define intCharCondition (l->lastTkn.id == T_Int || l->lastTkn.id == T_Char)
fillTypeValueFromLexer(u8, inte, intCharCondition)
fillTypeValueFromLexer(i32, inte, intCharCondition)
fillTypeValueFromLexer(u32, inte, intCharCondition)
fillTypeValueFromLexer(i64, inte, intCharCondition)
fillTypeValueFromLexer(u64, inte, intCharCondition)
fillTypeValueFromLexer(f32, flt, l->lastTkn.id == T_Flt)
fillTypeValueFromLexer(f64, flt, l->lastTkn.id == T_Flt)
#define tPr(type) { (Fonc)type##PrintWithSpaces, type##Fill, #type, { sizeof(type), alignof(type) } }
PrimitiveType primitives[] = { tPr(u8), tPr(i32), tPr(u32), tPr(i64), tPr(u64), tPr(f32), tPr(f64) };
//todo b for byte, s for signed, u for unsigned, f for float. The last 3 have their l, for long, versions
const u32 primitiveTypesQnt = (sizeof(primitives) / sizeof(primitives[0]));
void initPrimitiveTypesSymbols(){
	for (u32 i = 0; i < primitiveTypesQnt; i++){
		Symbol* s =  hashStrG(primitives[i].name);
		s->name = primitives[i].name;
		s->nameLen = strlen(primitives[i].name);
		s->scopeSymbolIdx = hashST(globalScopeStr, strlen(globalScopeStr), globalScopeStr, strlen(globalScopeStr)) - symbolTable;
		s->type = TYPE_ID;
		s->u.t.td = primitives[i].td;
	}
}
TypeDimensions getTypeDimensions(TypeID t){
	if (t.pointerLevel > 0) return (TypeDimensions){ sizeof(u32), alignof(u32) };
	return symbolTable[t.typeIdx].u.t.td;
}
void printValue(u8* dataMemory, TypeID type, u32 offset){
	if (type.pointerLevel > 0){
		printf("ADDRESS(%u)", *((u32*) &dataMemory[offset]));
		return;
	}
	for(u32 i = 0; i < primitiveTypesQnt; i++)
		if (type.typeIdx == hashStrG(primitives[i].name) - symbolTable){
			if (primitives[i].printFonc) return primitives[i].printFonc(&dataMemory[offset]);
		}
	Arena tmp;
	ArenaInit_(&tmp, NULL, UINT32_MAX);
	Symbol* typeS = &symbolTable[type.typeIdx];
	if (typeS->u.t.isUnion) printf("UNION");
	else printf("STRUCT");
	putchar('(');
	for (u32 i = 0; i < typeS->u.t.types.count; i++){
		TypeID typeId = typeS->u.t.types.arr[i].t;
		TypeDimensions td = getTypeDimensions(typeId);
		printValue(dataMemory, typeId, offset + ((typeS->u.t.isUnion) ? (0) : ((u64)ArenaAllocAlign_(&tmp, td.size, td.align, false))));
		if (i + 1 < typeS->u.t.types.count) printf(", ");
	}
	putchar(')');
}
void printVarSymbol(u8* dataMemory, Symbol* s){
	printSymbolNameWithSpaces(s, varSpaces);
	if(!s->u.v.onData){
		printf(" | Scope: ");
		printSymbolNameWithSpaces(&symbolTable[s->scopeSymbolIdx], scopeSpaces);
	}
	printf(" | Type: ");
	Symbol* type = &symbolTable[s->u.v.typeIdx];
	if (s->u.v.pointerLevel > 0) printPointerNameWithSpaces(s, typeSpaces);
	else printSymbolNameWithSpaces(type, typeSpaces);
	Var *v = &s->u.v;
	if (v->onData){
		printf(" | Address: %5u | Value: ", v->addressOffset);
		printValue(dataMemory, (TypeID){ s->u.v.typeIdx, s->u.v.pointerLevel }, s->u.v.addressOffset);
	} else printf(" | Offset: %5u", v->addressOffset);
	putchar('\n');
}
void printTypeSymbol(Symbol* s){
	printSymbolNameWithSpaces(s, typeSpaces);
	printf(" | Size: %3u | Align: %3u", s->u.t.td.size, s->u.t.td.align);
	if (s->u.t.types.arr){
		if (s->u.t.isUnion) printf(" | Union: (");
		else printf(" | Struct: (");
		for (u32 i = 0; i < s->u.t.types.count; i++){
			Symbol* type = &symbolTable[s->u.t.types.arr[i].t.typeIdx];
			printSymbolName(type);
			for (u32 j = 0; j < s->u.t.types.arr[i].t.pointerLevel; j++) putchar('*');
			putchar(' ');
			for (u32 j = 0; j < s->u.t.types.arr[i].nameLen; j++) putchar(s->u.t.types.arr[i].name[j]);
			if (i + 1 < s->u.t.types.count) printf(", ");
		}
		putchar(')');
	}
	putchar('\n');
}
void printFoncSymbol(Symbol* s){
	printSymbolNameWithSpaces(s, foncSpaces);
	u32 i = 0;
	if (s->u.f.returns){
		printf(" | Returns: ");
		Symbol* type = &symbolTable[s->u.f.foncArgs.arr[0].t.typeIdx];
		printSymbolName(type);
		for (u32 j = 0; j < s->u.f.foncArgs.arr[0].t.pointerLevel; j++) putchar('*');
		for (u32 j = type->nameLen + s->u.f.foncArgs.arr[0].t.pointerLevel; j < typeSpaces; j++) putchar(' ');
		i++;
	}
	printf(" | Args: (");
	for (; i < s->u.f.foncArgs.count; i++){
		Symbol* type = &symbolTable[s->u.f.foncArgs.arr[i].t.typeIdx];
		printSymbolName(type);
		for (u32 j = 0; j < s->u.f.foncArgs.arr[i].t.pointerLevel; j++) putchar('*');
		if (i + 1 < s->u.f.foncArgs.count) printf(", ");
	}
	putchar(')');
	printf(" | Align: %u", s->u.f.foncAlign);
	if (s->u.f.primitiveFonc) printf(" | CallIdx: %u", s->u.f.fu.callIdx);
	else {
		printf(" | InstIdx/CallIdx: %u", s->u.f.fu.instIdx);
		printf(" | LastRetInstIdx: %u", s->u.f.lastRetInstIdx);
	}
	printf(" | Computable: %s", ((s->u.f.computable) ? ("true") : ("false")));
	putchar('\n');
}
void printNonPrimitiveFoncs(){
	puts("\nFoncs (Non-primitives)");
	for (u32 i = 0; i < symbolTableSize; i++){
		Symbol* s = &symbolTable[i];
		if (s->name == NULL) continue;
		if (s->type == FONC_ID && !s->u.f.primitiveFonc) printFoncSymbol(s);
	}
}
void printSymbolTable(u8* dataMemory, bool printPrimitivesFoncs){
	puts("Types");
	for (u32 i = 0; i < symbolTableSize; i++){
		Symbol* s = &symbolTable[i];
		if (s->name == NULL) continue;
		if (s->type == TYPE_ID) printTypeSymbol(s);
	}
	puts("\nData Variables");
    for (u32 i = 0; i < symbolTableSize; i++){
		Symbol* s = &symbolTable[i];
		if (s->name == NULL) continue;
		if (s->type == VAR_ID && s->u.v.onData) printVarSymbol(dataMemory, s);
	}
	puts("\nFonc Variables");
	for (u32 i = 0; i < symbolTableSize; i++){
		Symbol* s = &symbolTable[i];
		if (s->name == NULL) continue;
		if (s->type == VAR_ID && !s->u.v.onData) printVarSymbol(dataMemory, s);
	}
	if (printPrimitivesFoncs){
		puts("\nFoncs (Primitives)");
		for (u32 i = 0; i < symbolTableSize; i++){
			Symbol* s = &symbolTable[i];
			if (s->name == NULL) continue;
			if (s->type == FONC_ID && s->u.f.primitiveFonc) printFoncSymbol(s);
		}
	}
	printNonPrimitiveFoncs();
	// printVarInfos();
}
void putChar(u32* charCounter, char c){
	putchar(c);
	(*charCounter)++;
}
void printVarInfos(){
	puts("\nVarInfos");
	for (u32 i = 0; i < varInfoTableSize; i++){
		u32 charCount = 0;
		VarInfo* vi = &varInfos[i];
		if (!vi->vID.varSymbol) continue;
		Symbol* scopeSymbol = &symbolTable[vi->vID.varSymbol->scopeSymbolIdx];
		for (u32 j = 0; j < scopeSymbol->nameLen; j++) putChar(&charCount,scopeSymbol->name[j]);
		for (u32 j = charCount; j < scopeSpaces; j++) putchar(' ');
		putchar(' '); putchar('|'); putchar(' ');
		charCount = 0;
		for (u32 j = 0; j < vi->vID.varSymbol->nameLen; j++) putChar(&charCount, vi->vID.varSymbol->name[j]);
		u32 typeIdx = vi->vID.varSymbol->u.v.typeIdx;
		u8 pointerLevel = vi->vID.varSymbol->u.v.pointerLevel;
		for (u32 j = 0; j < vi->vID.idxs.count; j++){
			if (pointerLevel > 0){
				putChar(&charCount, '[');
				if (vi->vID.idxs.arr[j] == 64736552){
					putChar(&charCount, 'x');
				} else {
					//todo fazer um macro pra isso aki q ja repetiu umas 3 4 vezes
					i32 length = snprintf(NULL, 0, "%u", vi->vID.idxs.arr[j]);
					c8* intStr = alloca(length);
					sprintf(intStr, "%u", vi->vID.idxs.arr[j]);
					for (u32 k = 0; k < length; k++) putChar(&charCount, intStr[k]);
				}
				putChar(&charCount, ']');
				pointerLevel--;
			} else {
				putChar(&charCount, '.');
				Symbol* tSymbol = &symbolTable[typeIdx];
				TypeID2 *tp = &tSymbol->u.t.types.arr[vi->vID.idxs.arr[j]];
				for (u32 k = 0; k < tp->nameLen; k++) putChar(&charCount, tp->name[k]);
				typeIdx = tp->t.typeIdx;
				pointerLevel = tp->t.pointerLevel;
			}
			// printf("%u ", vi->vID.idxs.arr[j]);
		}
		for (u32 j = charCount; j < varInfoSpaces; j++) putchar(' ');
		if (vi->arraySize > 0){
			printf(" | arraySize: ");
			i32 length = snprintf(NULL, 0, "%u", vi->arraySize);
			c8* intStr = alloca(length);
			sprintf(intStr, "%u", vi->arraySize);
			for (u32 k = 0; k < length; k++) putchar(intStr[k]);
		}
		putchar('\n');
	}
}