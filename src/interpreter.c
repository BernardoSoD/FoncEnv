#include "interpreter.h"
#include "arena.h"
#include "sodUtils.h"
#include "symbolTable.h"
#include <ctype.h>
#include <stdint.h>
#include <unistd.h>
extern Symbol symbolTable[];
extern ArrayVarArray arrayVars;
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdalign.h>
#include <math.h>
#include <time.h>
#include "logging.h"
#define sodassert2(x) \
    { \
        if (!(x)) { \
            i32 length = snprintf(NULL, 0, "assertFailed %s %u", __FILE__, __LINE__); \
            char* str = alloca(length); \
            sprintf(str, "assertFailed %s %u", __FILE__, __LINE__); \
            raiseDestruction(NULL, str); \
        } \
    }
Fonc foncs[foncsSize] = { 0 };
u8* memory;
u8 programErrorFlag = false;
Arena data2 = { 0 };
u32 dataSize, instsQnt, entryPoint, currentInst, stkFrame, stkSize;
u32 *insts;
#define defineArg(typeStr, pointerLevel, argStr) TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){ { hashStrG(toStr(typeStr)) - symbolTable, pointerLevel }, argStr, strlen(argStr) })
typedef struct ArgDef{ char* typeName; u32 pointerLevel; char* description; }ArgDef;
typedef struct FoncDef{ Fonc f; char* foncName; u8 computable; bool returns; ArgDef *args; u32 argCount;}FoncDef;
Symbol* primitiveFoncRegister(FoncDef fd, u32 callID, bool foncsAlreadyDefined){
    Symbol* s = foncSymbolRegister(fd.foncName, true, fd.returns);
    TypeID2ArrayNew(&s->u.f.foncArgs, fd.argCount);
    s->u.f.fu.callIdx = callID;
    if (!foncsAlreadyDefined){
        if (callID >= foncsSize) RaiseError("Aumenta o foncsSize ai chefe");
        if (foncs[callID]) {
            printf("\n%u\n", callID);
            RaiseError("Ja tinha uma funcao aki chefe");
        }
        foncs[callID] = fd.f;
    }
    s->u.f.computable = fd.computable;
    return s;
}
#define fP(name) (Fonc) name
#define fFName(name) fP(name), toStr(name)
#define u8t "u8", 0
#define u32t "u32", 0
#define u64t "u64", 0
#define i32t "i32", 0
#define i64t "i64", 0
#define f32t "f32", 0
#define f64t "f64", 0
#define u8p "u8", 1
#define u32p "u32", 1
#define u64p "u64", 1
#define i32p "i32", 1
#define i64p "i64", 1
#define f32p "f32", 1
#define f64p "f64", 1
#define a1(...) (ArgDef[]){__VA_ARGS__}
#define argsD(...) a1(__VA_ARGS__), sizeof(a1(__VA_ARGS__))/sizeof(ArgDef)
#define arg(...) { __VA_ARGS__ }
#define toStr(a) #a
#define boolFonc(foncSubName, type1, op) \
    void type1##foncSubName(type1##foncSubName##STRUCT* stk){ stk->r = stk->i1 op stk->i2; }
#define boolFoncB(foncSubName, type1) \
    { fFName(type1##foncSubName), true, true, argsD(arg(u8t, retVarStr), arg(#type1, 0, arg0Str), arg(#type1, 0, arg1Str)) },
#define opFonc(foncSubName, type1, op) \
    void type1##foncSubName(type1##foncSubName##STRUCT* stk){ stk->r = stk->i1 op stk->i2; }
#define opFoncB(foncSubName, type1) \
    { fFName(type1##foncSubName), true, true, argsD(arg(#type1, 0, retVarStr), arg(#type1, 0, arg0Str), arg(#type1, 0, arg1Str)) },
#define opFonc2(foncSubName, type1, op) \
    void type1##foncSubName(type1##foncSubName##STRUCT* stk){ stk->r = op stk->i1; }
#define opFonc2B(foncSubName, type1) \
    { fFName(type1##foncSubName), true, true, argsD(arg(#type1, 0, retVarStr), arg(#type1, 0, arg0Str)) },
#define opFonc3(foncSubName, type1, op) \
    void type1##foncSubName(type1##foncSubName##STRUCT* stk){ stk->r = stk->i1 op stk->i2; }
#define opFonc3B(foncSubName, type1) \
    { fFName(type1##foncSubName), true, true, argsD(arg(#type1, 0, retVarStr), arg(#type1, 0, arg0Str), arg(u8t, arg1Str)) },
#define foncsT1(type) \
boolFonc(eq, type, ==) \
boolFonc(neq, type, !=) \
boolFonc(gr, type, >) \
boolFonc(geq, type, >=) \
boolFonc(ls, type, <) \
boolFonc(leq, type, <=) \
opFonc(add, type, +) \
opFonc(sub, type, -) \
opFonc(mul, type, *) \
opFonc(div, type, /)
#define foncsT2(type) \
foncsT1(type) \
opFonc(mod, type, %)

#define foncsT1B(type) \
boolFoncB(eq, type) \
boolFoncB(neq, type) \
boolFoncB(gr, type) \
boolFoncB(geq, type) \
boolFoncB(ls, type) \
boolFoncB(leq, type) \
opFoncB(add, type) \
opFoncB(sub, type) \
opFoncB(mul, type) \
opFoncB(div, type)
#define foncsT2B(type) \
foncsT1B(type) \
opFoncB(mod, type)

foncsT2(i32)
foncsT2(i64)
foncsT2(u8)
foncsT2(u32)
foncsT2(u64)
foncsT1(f32)
void f32mod(f32modSTRUCT* stk){ stk->r = fmodf(stk->i1, stk->i2); }
foncsT1(f64)
void f64mod(f64modSTRUCT* stk){ stk->r = fmod(stk->i1, stk->i2); }
opFonc(and, u8, &&)
opFonc(or, u8, ||)
opFonc2(not, u8, !)
opFonc(bitand, u8, &)
opFonc(bitand, u32, &)
opFonc(bitand, u64, &)
opFonc(bitor, u8, |)
opFonc(bitor, u32, |)
opFonc(bitor, u64, |)
opFonc(bitxor, u8, ^)
opFonc(bitxor, u32, ^)
opFonc(bitxor, u64, ^)
opFonc2(bitnot, u8, ~)
opFonc2(bitnot, u32, ~)
opFonc2(bitnot, u64, ~)
opFonc3(lshift, u8, <<)
opFonc3(lshift, u32, <<)
opFonc3(lshift, u64, <<)
opFonc3(rshift, u8, >>)
opFonc3(rshift, u32, >>)
opFonc3(rshift, u64, >>)
void exitProgram(exitProgramSTRUCT* stk){ programErrorFlag = true; currentInst = instsQnt; }
char* strOverflowMsg = "Run-time Error: String Overflow";
void raiseDestruction(void* stk, char* errorMsg){
    puts(errorMsg);
    printf("Current Inst: %u\n", currentInst);
    exitProgram(stk);
}
void c8ConcatIntern(c8ConcatInternSTRUCT* stk){
    u32* count = (u32*)&memory[stk->countAdd];
    u32* size = (u32*)&memory[stk->sizeAdd];
    if (*count + 1 > *size) return raiseDestruction(stk, strOverflowMsg);
    char* str = (char*)&memory[stk->str];
    str[(*count)++] = stk->c;
}
void bConcatIntern(bConcatInternSTRUCT* stk){
    char* boolStr = ((stk->b == 0) ? "false" : "true");
    u32 boolStrCount = ((stk->b == 0) ? (5) : (4));
    u32* count = (u32*)&memory[stk->countAdd];
    u32* size = (u32*)&memory[stk->sizeAdd];
    if (*count + boolStrCount > *size) return raiseDestruction(stk, strOverflowMsg);
    char* str = (char*)&memory[stk->str];
    memcpy(&str[*count], boolStr, boolStrCount);
    (*count) += boolStrCount;
}
#define concatFonc(type, pattern) \
    void type##ConcatIntern(type##ConcatInternSTRUCT* stk){ \
        u32* count = (u32*)&memory[stk->countAdd]; \
        u32* size = (u32*)&memory[stk->sizeAdd]; \
        i32 length = snprintf(NULL, 0, pattern, stk->elem); \
        char* str = alloca(length); \
        if ((*count) + length > *size) return raiseDestruction(stk, strOverflowMsg); \
        sprintf(str, pattern, stk->elem); \
        char* str2 = (char*)&memory[stk->str]; \
        memcpy(&str2[*count], str, length); \
        (*count) += length; \
    }
#define concatFoncB(type) \
    { fFName(type##ConcatIntern), true, false, argsD(arg(u8p, "str"), arg(u32p, "countAdd"), arg(u32p, "sizeAdd"), arg(#type, 0, arg1Str)) },
void printIntern(printInternSTRUCT* stk){
    char* str = (char*) &memory[stk->str];
    for (u32 i = 0; i < stk->count; i++) putchar(str[i]);
}
concatFonc(u8, "%hhu")
concatFonc(i32, "%d")
concatFonc(u32, "%u")
concatFonc(f32, "%f")
concatFonc(i64, "%lld")
concatFonc(u64, "%llu")
concatFonc(f64, "%lf")
concatFonc(add, "%x")
void f32ConcatPreciseIntern(f32ConcatPreciseInternSTRUCT* stk){
    u32* count = (u32*)&memory[stk->countAdd];
    u32* size = (u32*)&memory[stk->sizeAdd];
    i32 length = snprintf(NULL, 0, "%hhu", stk->decimalDigits);
    char* digitsStr = alloca(length);
    i32 lenDigits = sprintf(digitsStr, "%hhu", stk->decimalDigits);
    char* pattern = alloca(length + 3);
    pattern[0] = '%';
    pattern[1] = '.';
    for(i32 i = 0; i < lenDigits; i++) pattern[i + 2] = digitsStr[i];
    pattern[length + 2] = 'f';
    length = snprintf(NULL, 0, pattern, stk->elem);
    char* str = alloca(length);
    if (*count + length > *size) return raiseDestruction(stk, strOverflowMsg);
    sprintf(str, pattern, stk->elem);
    char* str2 = (char*)&memory[stk->str];
    memcpy(&str2[*count], str, length);
    (*count) += length;
}
void f64ConcatPreciseIntern(f64ConcatPreciseInternSTRUCT* stk){
    u32* count = (u32*)&memory[stk->countAdd];
    u32* size = (u32*)&memory[stk->sizeAdd];
    i32 length = snprintf(NULL, 0, "%hhu", stk->decimalDigits);
    char* digitsStr = alloca(length);
    i32 lenDigits = sprintf(digitsStr, "%hhu", stk->decimalDigits);
    char* pattern = alloca(length + 4);
    pattern[0] = '%';
    pattern[1] = '.';
    for(i32 i = 0; i < lenDigits; i++) pattern[i + 2] = digitsStr[i];
    pattern[length + 2] = 'l';
    pattern[length + 3] = 'f';
    length = snprintf(NULL, 0, pattern, stk->elem);
    if ((*count) + length > *size) return raiseDestruction(stk, strOverflowMsg);
    char* str = alloca(length);
    sprintf(str, pattern, stk->elem);
    char* str2 = (char*)&memory[stk->str];
    memcpy(&str2[(*count)], str, length);
    (*count) += length;
}
#define castFonc(type1, type2) \
    void type1##to##type2(type1##to##type2##STRUCT* stk){ stk->r = stk->c; }
#define castFoncB(type1, type2) \
    { fFName(type1##to##type2), true, true, argsD(arg(#type2, 0, retVarStr), arg(#type1, 0, arg0Str)) },
#define castFoncT1(type1) \
castFonc(type1, u8) \
castFonc(type1, i32) \
castFonc(type1, u32) \
castFonc(type1, f32) \
castFonc(type1, i64) \
castFonc(type1, u64) \
castFonc(type1, f64)
#define castFoncT1B(type1) \
castFoncB(type1, u8) \
castFoncB(type1, i32) \
castFoncB(type1, u32) \
castFoncB(type1, f32) \
castFoncB(type1, i64) \
castFoncB(type1, u64) \
castFoncB(type1, f64)
castFoncT1(u8)
castFoncT1(i32)
castFoncT1(u32)
castFoncT1(f32)
castFoncT1(i64)
castFoncT1(u64)
castFoncT1(f64)
void addtou32(addtou32STRUCT* stk) { stk->r = stk->c; }
void pointerArithmetic(pointerArithmeticSTRUCT* stk){ stk->ret = stk->ptr + stk->idx * stk->dataSize; }
void pointerIncrement(pointerIncrementSTRUCT* stk){ stk->ret = stk->ptr + stk->incr; }
void asserte(asserteSTRUCT* stk){
    if (!stk->condition){
        char* str = (char*) &memory[stk->strAdd];
        while(*str != '\0') {
            putchar(*str);
            str++;
        }
        return exitProgram(NULL);
    }
}
u32 calculateFoncAlign(TypeID2Array* tida){
    if (tida->count != tida->size) RaiseError("Tem alguma funcao com definicao incorreta por ai");
    u32 foncAlign = 1;
    for (u32 i = 0; i < tida->count; i++){
        TypeDimensions td = getTypeDimensions(tida->arr[i].t);
        if (td.align > foncAlign) foncAlign = td.align;
    }
    return foncAlign;
}
void randSetSeed(randSetSeedSTRUCT* stk){ srand(stk->seed); }
// NOTE: returns a random percentage from 0 to 100% or 0.00f to 1.00f
void randPercentage(randPercentageSTRUCT* stk){ stk->ret = (((f32)rand()) / ((f32)RAND_MAX)); }
// NOTE: min max included
void randNumber(randNumberSTRUCT* stk){ stk->ret = (rand()%(abs(stk->max - stk->min) + 1) + stk->min); }
void getTime(getTimeSTRUCT* stk){ stk->ret = time(NULL); }
// NOTE: see devdocs.io for all file access modes. If the function returns 0 an error occurred.
void fileOpen(fileOpenSTRUCT* stk){
    stk->fileID = (u64) fopen((char*)&memory[stk->cStrFileName], (char*)&memory[stk->cStrFileAccessMode]);
    // if(stk->fileID == 0) return raiseDestruction(NULL, "fileOpen failed");
}
void fileSeek(fileSeekSTRUCT* stk){
    if (fseek((FILE*)stk->fileID, stk->offset, stk->seekOption)) return raiseDestruction(NULL, "fileSeek failed");
}
void fileTell(fileTellSTRUCT* stk){
    i64 ret = ftell((FILE*)stk->fileID);
    if (ret == -1) return raiseDestruction(NULL, "fileTell failed");
    stk->retSize = ret;
}
void fileClose(fileCloseSTRUCT* stk){
    if (fclose((FILE*)stk->fileID) == EOF) return raiseDestruction(NULL, "fileClose failed");
}
void fileRead(fileReadSTRUCT* stk){
    FILE* arq = (FILE*)stk->fileID;
    size_t charactersRead = fread(&memory[stk->outBuffer], 1, stk->bytesCount, arq);
    if (charactersRead != stk->bytesCount){
        if (feof(arq)) return raiseDestruction(NULL, "unexpected end of file in fileRead");
        else if (ferror(arq)) return raiseDestruction(NULL, "fileRead failed");
    }
}
void fileWrite(fileWriteSTRUCT* stk){
    FILE* arq = (FILE*)stk->fileID;
    size_t charactersWrote = fwrite(&memory[stk->outBuffer], 1, stk->bytesCount, arq);
    if (charactersWrote != stk->bytesCount)
        return raiseDestruction(NULL, "fileWrite failed");
}
void sinF(sinFSTRUCT* stk){ stk->ret = sinf(stk->rad); }
void cosF(cosFSTRUCT* stk){ stk->ret = cosf(stk->rad); }
void absd(absdSTRUCT* stk){ stk->ret = labs(stk->arg); }
void absld(absldSTRUCT* stk){ stk->ret = llabs(stk->arg); }
void absf(absfSTRUCT* stk){ stk->ret = fabsf(stk->arg); }
void abslf(abslfSTRUCT* stk){ stk->ret = fabs(stk->arg); }
void f32floor(f32floorSTRUCT* stk){ stk->ret = floorf(stk->arg); }
void atanF(atanFSTRUCT* stk){ stk->ret = atanf(stk->arg); }
void isAlpha(isAlphaSTRUCT* stk){ stk->ret = isalpha(stk->character); }
void isSpace(isSpaceSTRUCT* stk){ stk->ret = isspace(stk->character); }
void isDigit(isDigitSTRUCT* stk){ stk->ret = isdigit(stk->character); }
void isLower(isLowerSTRUCT* stk){ stk->ret = islower(stk->character); }
void isUpper(isUpperSTRUCT* stk){ stk->ret = isupper(stk->character); }
void isPunct(isPunctSTRUCT* stk){ stk->ret = ispunct(stk->character); }
void isControl(isControlSTRUCT* stk){ stk->ret = iscntrl(stk->character); }
void memcpyb(memcpybSTRUCT* stk){ memcpy(&memory[stk->destAdd], &memory[stk->origAdd], stk->size); }
void memsetb(memsetbSTRUCT* stk){
    memset(&memory[stk->destAdd], stk->byte, stk->size);
    // Apenas algo interessante: a gramatica de C aceita algo tipo array[index1, index2, index3] e o index3
    // eh o indice usado na operacao em si, mas eu n tenho a minima ideia praq serve os outros valores antes
    // da ultima virgula. PQ ISSO EH ACEITO???
    // Edit: Akele momento q vc percebe q array[index] e index[array] sao sempre aceitos nessa linguagem... meu deus
    // Edit2: you can actually have whole code subroutine inside index1 and index2 in the first example i gave here... what the fuck
    /*
        Ex:
        #include <stdio.h>
        int whatAmIDoing(int* arr, int count){
            return 0[0[arr] *= ((count == 1) ? count : whatAmIDoing(arr, --count)), arr];
        }
        int main(){
            // NOTE: quite entertainment changing the count of things in the array
            // changing the numbers, changing the operation inside the function "whatAmIDoing" ,
            // and using the actual numbers inside the array. But I cant believe this is allowed in this lang
            int arr[] = { 10, 6, 5 };
            printf("%d", whatAmIDoing(arr, sizeof(arr) / sizeof(arr[0])));
        }
    */
}
void getCWD(getCWDSTRUCT* stk){
    char* buf = (char*)&memory[stk->c8Add];
    buf = getcwd(buf, stk->bufSize);
    if(!buf) return raiseDestruction(stk, "getCWD internal error");
    stk->strSize = strlen(buf);
}
void memmoveb(memmovebSTRUCT* stk){ memmove(&memory[stk->destAdd], &memory[stk->origAdd], stk->size); }
void strtou32(strtou32STRUCT* stk){
    char* str = (char*)&memory[stk->str];
    char* end;
    stk->ret = strtoul(str, &end, stk->base);
    if(stk->out_add != 0){
        add* address = (add*)&memory[stk->out_add];
        *address = end - ((char*)memory);
    }
}
// indexGuarantee
void ig(igSTRUCT* stk){
    // Accessing info outside of workspace...
    u32 pointerBeforeIg = *((u32*)(((void*)stk) - sizeof(add)));
    if (pointerBeforeIg == 0){
        printf("NULL pointer exception: ");
        char* str = (char*) &memory[stk->strAdd];
        while(*str != '\0') {
            putchar(*str);
            str++;
        }
        return exitProgram(NULL);
    }
    if (stk->idx >= stk->arraySize){
        char* str = (char*) &memory[stk->strAdd];
        while(*str != '\0') {
            putchar(*str);
            str++;
        }
        return exitProgram(NULL);
    }
    stk->r = stk->idx;
}
void sqrtF(sqrtFSTRUCT* stk){ stk->ret = sqrtf(stk->arg); }
FoncDef fArr[] = {
    // Eu amo MACROs meu deus, facilita tanto -> isso por conta dessa gramatica ridicula da linguagem tb kkkk
    foncsT2B(i32)
    foncsT2B(i64)
    foncsT2B(u8)
    foncsT2B(u32)
    foncsT2B(u64)
    foncsT1B(f32)
    opFoncB(mod, f32)
    foncsT1B(f64)
    opFoncB(mod, f64)
    opFoncB(and, u8)
    opFoncB(or, u8)
    opFonc2B(not, u8)
    opFoncB(bitand, u8)
    opFoncB(bitand, u32)
    opFoncB(bitand, u64)
    opFoncB(bitor, u8)
    opFoncB(bitor, u32)
    opFoncB(bitor, u64)
    opFoncB(bitxor, u8)
    opFoncB(bitxor, u32)
    opFoncB(bitxor, u64)
    opFonc2B(bitnot, u8)
    opFonc2B(bitnot, u32)
    opFonc2B(bitnot, u64)
    opFonc3B(lshift, u8)
    opFonc3B(lshift, u32)
    opFonc3B(lshift, u64)
    opFonc3B(rshift, u8)
    opFonc3B(rshift, u32)
    opFonc3B(rshift, u64)
    concatFoncB(u8)
    concatFoncB(i32)
    concatFoncB(u32)
    concatFoncB(f32)
    concatFoncB(i64)
    concatFoncB(u64)
    concatFoncB(f64)
    castFoncT1B(u8)
    castFoncT1B(i32)
    castFoncT1B(u32)
    castFoncT1B(f32)
    castFoncT1B(i64)
    castFoncT1B(u64)
    castFoncT1B(f64)
    { fFName(exitProgram), true, false, argsD() },
    { fFName(pointerArithmetic), true, true, argsD(arg(u32t, retVarStr), arg(u8p, "pointer"), arg(u32t, "index"), arg(u32t, "dataSize")) },
    { (Fonc)pointerIncrement, "pointerIncrement_", true, true, argsD(arg(u32t, retVarStr), arg(u8p, "pointer"), arg(u32t, "increment")) },
    { fFName(memcpyb), true, false, argsD(arg("u8", 1, "destinationAddress"), arg("u8", 1, "originAddress"), arg("u32", 0, "bytesCount")) },
    { fFName(memsetb), true, false, argsD(arg("u8", 1, "destinationAddress"), arg("u8", 0, "byte"), arg("u32", 0, "bytesCount")) },
    { fFName(memmoveb), true, false, argsD(arg("u8", 1, "destinationAddress"), arg("u8", 1, "originAddress"), arg("u32", 0, "bytesCount")) },
    { fFName(asserte), true, false, argsD(arg(u8t, "condition"), arg(u8p, "failMsg")) },
    { fFName(cosF), true, true, argsD(arg(f32t, retVarStr), arg(f32t, arg0Str))},
    { fFName(sinF), true, true, argsD(arg("f32", 0, retVarStr), arg("f32", 0, arg0Str)) },
    { fFName(absd), true, true, argsD(arg("i32", 0, retVarStr), arg("i32", 0, arg0Str)) },
    { fFName(absld), true, true, argsD(arg("i64", 0, retVarStr), arg("i64", 0, arg0Str)) },
    { fFName(absf), true, true, argsD(arg("f32", 0, retVarStr), arg("f32", 0, arg0Str)) },
    { fFName(abslf), true, true, argsD(arg("f64", 0, retVarStr), arg("f64", 0, arg0Str)) },
    { fFName(atanF), true, true, argsD(arg("f32", 0, retVarStr), arg("f32", 0, "arg")) },
    { fFName(randSetSeed), false, false, argsD(arg(u32t, "seed")) },
    { fFName(randPercentage), false, true, argsD(arg(f32t, retVarStr)) },
    { fFName(randNumber), false, true, argsD(arg(i32t, retVarStr), arg(i32t, "min"), arg(i32t, "max")) },
    { fFName(strtou32), true, true, argsD(arg("u32", 0, retVarStr), arg("u8", 1, "charBufferAddress"), arg("u8", 2, "outAddress"), arg("u8", 0, "base")) },
    { fFName(addtou32), true, true, argsD(arg(u32t, retVarStr), arg(u8p, "address")) },
    { fFName(addConcatIntern), true, false, argsD(arg(u8p, "str"), arg(u32p, "countAdd"), arg(u32p, "sizeAdd"), arg(u8p, "address")) },
    { fFName(c8ConcatIntern), true, false, argsD(arg(u8p, "str"), arg(u32p, "countAdd"), arg(u32p, "sizeAdd"), arg(u8t, "character")) },
    { fFName(bConcatIntern), true, false, argsD(arg(u8p, "str"), arg(u32p, "countAdd"), arg(u32p, "sizeAdd"), arg(u8t, "boolean")) },
    { fFName(f32ConcatPreciseIntern), true, false, argsD(arg(u8p, "str"), arg(u32p, "countAdd"), arg(u32p, "sizeAdd"), arg("f32", 0, "elem"), arg("u8", 0, "decimalDigits")) },
    { fFName(f64ConcatPreciseIntern), true, false, argsD(arg(u8p, "str"), arg(u32p, "countAdd"), arg(u32p, "sizeAdd"), arg("f64", 0, "elem"), arg("u8", 0, "decimalDigits")) },
    { fFName(printIntern), false, false, argsD(arg(u8p, "str"), arg(u32t, "count")) },
    { fFName(fileOpen), false, true, argsD(arg("u64", 0, retVarStr), arg("u8", 1, "cStrFilePath"), arg("u8", 1, "cStrFileAccessMode")) },
    { fFName(fileSeek), false, false, argsD(arg("u64", 0, "fileID"), arg("u32", 0, "offset"), arg("u8", 0, "seekOption")) },
    { fFName(fileTell), false, true, argsD(arg("u32", 0, retVarStr), arg("u64", 0, "fileID")) },
    { fFName(fileClose), false, false, argsD(arg("u64", 0, "fileID")) },
    { fFName(fileRead), false, false, argsD(arg("u64", 0, "fileID"), arg("u32", 0, "bytesCount"), arg("u8", 1, "inBuffer")) },
    { fFName(fileWrite), false, false, argsD(arg("u64", 0, "fileID"), arg("u32", 0, "bytesCount"), arg("u8", 1, "outBuffer")) },
    { fFName(isAlpha), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(isSpace), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(isDigit), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(isLower), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(isUpper), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(isPunct), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(isControl), true, true, argsD(arg("u8", 0, retVarStr), arg("u8", 0, "character")) },
    { fFName(getTime), false, true, argsD(arg(u64t, retVarStr)) },
    { fFName(f32floor), true, true, argsD(arg("f32", 0, retVarStr), arg("f32", 0, arg0Str)) },
    { fFName(sqrtF), true, true, argsD(arg("f32", 0, retVarStr), arg("f32", 0, "arg")) },
    { fFName(ig), true, true, argsD(arg(u32t, retVarStr), arg(u32t, "idx"), arg(u32t, "arraySize"), arg(u8p, "failMsg"))}
};
void initInterpretStuffAndSymbols(bool foncsAlreadyDefined){
    for(u32 i = 0; i < sizeof(fArr)/ sizeof(FoncDef); i++){
        Symbol* s = primitiveFoncRegister(fArr[i], i, foncsAlreadyDefined);
        for(u32 j = 0; j < fArr[i].argCount; j++){
            ArgDef thisA = fArr[i].args[j];
            TypeID2ArrayAdd(&s->u.f.foncArgs, (TypeID2){{hashStrG(thisA.typeName) - symbolTable, thisA.pointerLevel}, thisA.description, strlen(thisA.description)});
        }
        s->u.f.foncAlign = calculateFoncAlign(&s->u.f.foncArgs);
    }
}
size_t memSize;
void* getSAddress(){
    u32 argValue = insts[++currentInst];
    if (argValue + stkFrame >= memSize) raiseDestruction(NULL, "Stack Overflow");
    return &memory[argValue + stkFrame];
}
void* getDAddress(){
    u32 argValue = insts[++currentInst];
    if (!data2.buf){
        if (argValue >= dataSize) raiseDestruction(NULL, "Invalid Memory Address");
        return &memory[argValue];
    }
    if (argValue >= dataSize + data2.buf_len) raiseDestruction(NULL, "Invalid Memory Address");
    if (argValue < dataSize) return &memory[argValue];
    return &data2.buf[argValue - dataSize];
}
u32 getValue(){ return insts[++currentInst]; }
void initAndReadToU32Array(u32Array* us, FILE* arq){
    u32 tempSize;
    fread(&tempSize, sizeof(u32), 1, arq);
    u32ArrayNew(us, tempSize);
    us->count = tempSize;
    fread(us->arr, sizeof(u32), tempSize, arq);
}
void loadProgFile(char* progFile, u32Array* startBlockIdxs, u32Array* endBlockIdxs, u32Array* expressionEndIdxs){
    FILE* arq = fopen(progFile, "rb");
    if (!arq) RaiseError("fopen error");
    fread(&dataSize, sizeof(u32), 1, arq);
    stkFrame = dataSize;
    fread(&stkSize, sizeof(u32), 1, arq);
    memSize = dataSize + stkSize;
    if (memSize > UINT32_MAX) RaiseError("Program passed the 4GB limit");
    memory = calloc(memSize, 1);
    fread(memory, sizeof(char), memSize, arq);
    fread(&entryPoint, sizeof(u32), 1, arq);
    fread(&instsQnt, sizeof(u32), 1, arq);
    insts = malloc(sizeof(u32) * instsQnt);
    fread(insts, sizeof(u32), instsQnt, arq);
    if(startBlockIdxs && endBlockIdxs && expressionEndIdxs){
        initAndReadToU32Array(startBlockIdxs, arq);
        initAndReadToU32Array(endBlockIdxs, arq);
        initAndReadToU32Array(expressionEndIdxs, arq);
    }
    fclose(arq);
}
void saveProgFile(char* progFile, void* dataBuf, u32 dataSize, void* data2Buf, u32 data2Size, void* stackBuf, u32 stkSize, 
        u32 entryPoint, u32 instsCount, u32* instsBuf, u32Array* startBlockIdxs, u32Array* endBlockIdxs, u32Array* expressionEndIdxs){
    FILE* arq = fopen(progFile, "wb");
    if (!arq) RaiseError("fopen error");
    u32 totalDataSize = dataSize + data2Size;
    fwrite(&totalDataSize, sizeof(u32), 1, arq);
    fwrite(&stkSize, sizeof(u32), 1, arq);
    fwrite(dataBuf, sizeof(char), dataSize, arq);
    if(data2Buf) fwrite(data2Buf, sizeof(char), data2Size, arq);
    fwrite(stackBuf, sizeof(char), stkSize, arq);
    fwrite(&entryPoint, sizeof(u32), 1, arq);
    fwrite(&instsCount, sizeof(u32), 1, arq);
    fwrite(instsBuf, sizeof(u32), instsCount, arq);
    if(startBlockIdxs){ // && endBlockIdxs && expressionEndIdxs
        fwrite(&startBlockIdxs->count, sizeof(u32), 1, arq);
        fwrite(startBlockIdxs->arr, sizeof(u32), startBlockIdxs->count, arq);
        fwrite(&endBlockIdxs->count, sizeof(u32), 1, arq);
        fwrite(endBlockIdxs->arr, sizeof(u32), endBlockIdxs->count, arq);
        fwrite(&expressionEndIdxs->count, sizeof(u32), 1, arq);
        fwrite(expressionEndIdxs->arr, sizeof(u32), expressionEndIdxs->count, arq);
    }
    fclose(arq);
}
void interpretInst(u32 ins){
    if (ins == UPDATESTKF_C){
        stkFrame += getValue();
    } else if (ins == MOVSS_C){
        // Mov command family: Moves data to an address (arg1) from an address (arg2) with a certain amount of bytes (arg3)
        // S means the address is a stack address, D means its a data address, V means its a hard-coded value
        memcpy(getSAddress(), getSAddress(), getValue());
    } else if (ins == MOVSD_C){
        memcpy(getSAddress(), getDAddress(), getValue());
    } else if (ins == MOVSV_C){
        void* stk = getSAddress();
        u32 value = getValue();
        memcpy(stk, &value, getValue());
    } else if (ins == JMPT_C){ // T comes from "true"
        u32 newInst = getValue();
        currentInst = newInst - 1; // - 1 comes from the currentInst++ from the 'for'
    } else if (ins == JMPS_C){
        u8* stk = getSAddress();
        u32 newInst = getValue();
        if(*stk != 0) currentInst = newInst - 1;
    } else if (ins == JMP2S_C){
        u8* stk = getSAddress();
        u32 newInst = getValue();
        if(*stk == 0) currentInst = newInst - 1;
    } else if (ins == RET_C){
        u32* retStk = getSAddress();
        currentInst = *retStk - 1;
    } else if (ins == CALL_C){
        u32 foncIdx = getValue();
        foncs[foncIdx](&memory[stkFrame + getValue()]);
    } else if (ins == MOVADDS_C){
        // Moves the stack address of arg2 to arg1
        void* stk = getSAddress();
        u32 address = getSAddress() - ((void*)memory);
        memcpy(stk, &address, sizeof(u32));
    } else if (ins == MOVACCESSINGADDSS_C){ // NOTE: Appears when reading with arr access
        // Moves data to arg1 by accessing the pointer in arg2
        void* stk = getSAddress();
        u32* pointer = getSAddress();
        if (*pointer >= memSize) {
            printf("currentInst: %d\n", currentInst);
            RaiseError("Invalid Memory Address2a");
        }
        void* src = &memory[*pointer];
        memcpy(stk, src, getValue());
    } else if (ins == ACCESSINGADDMOVSS_C){ // NOTE: Appears when setting a value into a pointer that was calculated using arr access operator
        u32* pointer = getSAddress();
        if (*pointer >= memSize) {
            printf("currentInst: %d\n", currentInst);
            RaiseError("Invalid Memory Address3");
        }
        void* dest = &memory[*pointer];
        void* stk2 = getSAddress();
        memcpy(dest, stk2, getValue());
    } else if (ins == DONOTHING_C){}
    else raiseDestruction(NULL, "Faltou implementar algo?");
}
void interpretInsts(u32 start, u32 finish){
    for(currentInst = start; currentInst < finish; currentInst++)
        interpretInst(insts[currentInst]);
}
// My program: ([Data][Instructions])["Stack"], the first two areas are saved with a file
// and the last will have a maximum size fixed by the interpreter. The code cant change itself
// because it wont be able to reference it (technically there are ways to do it but its not recommended)
void interpret(char* progFile){
    loadProgFile(progFile, NULL, NULL, NULL);
    sodassert(((uintptr_t)&memory[stkFrame]) % 4 == 0 && ((uintptr_t)&memory[stkFrame]) % 8 == 0 && ((uintptr_t)&memory[stkFrame]) % 16 == 0); // Endereço tem q tar alinhado
    interpretInsts(entryPoint, instsQnt);
    printf("\nInstructionCount: %u\n", instsQnt);
    free(memory);
}
u32 printArg(u8 argType, u32 arg){
    if (argType == StackAddress_AT) return printf(" SAdd(%u)", arg);
    else if (argType == DataAddress_AT) return printf(" DAdd(%u)", arg);
    else if (argType == Value_AT) return printf(" V(%d)", arg);
    return 0;
}
typedef struct PrimitiveCommandInfo{
    char* name;
    u32 argsSize;
    u8 *argTypes;
}PrimitiveCommandInfo;
#define arraySize(arrayName) (sizeof(arrayName) / sizeof(arrayName[0]))
u8 updateStkTypes[] = { Value_AT };
u8 movSSTypes[] = { StackAddress_AT, StackAddress_AT, Value_AT };
u8 movSDTypes[] = { StackAddress_AT, DataAddress_AT, Value_AT };
u8 movSVTypes[] = { StackAddress_AT, Value_AT, Value_AT };
u8 jmpTTypes[] = { Value_AT };
u8 jmpSTypes[] = { StackAddress_AT, Value_AT };
u8 jmp2STypes[] = { StackAddress_AT, Value_AT };
u8 retTypes[] = { StackAddress_AT };
u8 callTypes[] = { Value_AT, Value_AT };
u8 movAddSTypes[] = { StackAddress_AT, StackAddress_AT };
u8 movAccessingAddSSTypes[] = { StackAddress_AT, StackAddress_AT, Value_AT };
u8 accessingAddMovSSTypes[] = { StackAddress_AT, StackAddress_AT, Value_AT };
PrimitiveCommandInfo commands[] = {
    { "UpdateStk", arraySize(updateStkTypes), updateStkTypes }, 
    { "MovSS", arraySize(movSSTypes), movSSTypes },
    { "MovSD", arraySize(movSDTypes), movSDTypes },
    { "MovSV", arraySize(movSVTypes), movSVTypes },
    { "JmpT", arraySize(jmpTTypes), jmpTTypes },
    { "JmpS", arraySize(jmpSTypes), jmpSTypes },
    { "Jmp2S", arraySize(jmp2STypes), jmp2STypes },
    { "Ret", arraySize(retTypes), retTypes },
    { "Call", arraySize(callTypes), callTypes },
    { "MovAddS", arraySize(movAddSTypes), movAddSTypes },
    { "MovAccessingAddSS", arraySize(movAccessingAddSSTypes), movAccessingAddSSTypes },
    { "AccessingAddMovSS", arraySize(accessingAddMovSSTypes), accessingAddMovSSTypes },
    { "DoNothing", 0, NULL },
};
void printCommandIdx(u32 commandIdx){
    printf("%4u: ", commandIdx);
}
u32 printInst(u32* insts, u32 i){
    u32 ins = insts[i];
    PrimitiveCommandInfo command = commands[ins];
    char* commandName = ((ins < arraySize(commands)) ? (command.name) : ("UnknownCommand"));
    u32 charsCount = 0;
    charsCount += printf("%4u %s:", i, commandName);
    for(u32 j = 0; j < command.argsSize; j++)
        charsCount += printArg(command.argTypes[j], insts[i + j + 1]);
    return charsCount;
}
void printInstructions(u32 entryPoint, u32 instCount, u32* insts){
    sodassert(COMMAND_COUNT_C == sizeof(commands)/sizeof(commands[0]));
    printf("\nEntry Point: %u\n", entryPoint);
    u32 i = 0;
    while (i < instCount){
        u32 ins = insts[i];
        PrimitiveCommandInfo command = commands[ins];
        printInst(insts, i);
        i += command.argsSize + 1;
        putchar('\n');
    }
    putchar('\n');
}
typedef struct CommandLine{ u32 cmdHeadIdx; u8 computable; }CommandLine;
typedef struct Variable{ u32 addressValue; u8 addressType; u8 computable; u8 blkLvl; }Variable;
ArrayDecl(VariableArray, Variable)
ArrayImpl(VariableArray, Variable)
typedef struct VariableOrNot{ bool success; u32 vIdx; }VariableOrNot;
VariableOrNot VariableArrayContains(VariableArray* vars, u32 addressValue, u8 addressType){
    for(u32 i = 0; i < vars->count; i++){
        Variable v = vars->arr[i];
        if(v.addressValue == addressValue & v.addressType == addressType)
            return (VariableOrNot){ true, i };
    }
    return (VariableOrNot){ false };
}
void uncompAVar(VariableArray* vars, Symbol* scope, Variable* var);
//* eh akilo, qlqr coisa complexa q vc for fazer, por definicao, vai ter uma quantidade de efeitos, consequencias e variaveis
//* q sera incapaz de manter na cabeca num instante anterior à construção da ideia. Podemos simplificar coisas dado q mudamos algumas
//* definicoes, como por exemplo oq ta em 'data' agr eh constante. Isto eh possivel por conta de padroes q so dps de construida
//* agr eu consigo enxergar. Alem disso essa ideia do construtor dinamico do union sera retirada pq n traz beneficio e eh contra
//* as proprias diretrizes da ideia em si, de sempre determinar o tipo das coisas como lembrete e para trazer menos bugs na hr q
//* mudar o tipo de qlqr coisa. Prefira sempre iterar doq ficar planejando e pensando dms. Iterar e experimentar eh mais simples,
//* direto e confiavel.
void newVariableInWorkspaceLeftOperand(Symbol* scope, VariableArray* vars, u32 currentIdx, u8 computable, u8 blkLvl){
    u32 leftOperandValue = insts[currentIdx + 1];
    VariableOrNot v = VariableArrayContains(vars, leftOperandValue, StackAddress_AT);
    if (!v.success){
        // setting comp to true to handle false case below
        VariableArrayAdd(vars, (Variable){ .addressValue = leftOperandValue, .addressType = StackAddress_AT, .computable = true, .blkLvl = blkLvl });
        v.vIdx = vars->count - 1;
        logging("susssuc", "New var, address: S(", leftOperandValue, "), comp: ", boolToCStr(computable), ", blkLvl: ", blkLvl, '\n');
    } else {
        // setting comp to true to handle false case below
        vars->arr[v.vIdx].computable = true;
        logging("susssuc", "Updated var, address: S(", leftOperandValue, "), comp: ", boolToCStr(computable), ", blkLvl: ", vars->arr[v.vIdx].blkLvl, '\n');
    }
    if (!computable)
        uncompAVar(vars, scope, &vars->arr[v.vIdx]);
}
// Minha simplificacao:
//  Uma função eh composta por escopos e comandos, qnd qlqr um destes eh incomputavel ela tb eh
//  Um escopo eh composto por varios comandos, se um for incomputavel ela inteira tb eh
//  Um comando eh composto por varias partes, se uma destas for incomputavel ele inteiro tb eh
void addGlobalVars(VariableArray* vars){
    for (u32 i = 0; i < symbolTableSize; i++){
		Symbol* s = &symbolTable[i];
		if (s->type == VAR_ID && s->u.v.onData){
            VariableArrayAdd(vars, (Variable){ .addressValue = s->u.v.addressOffset, .addressType = DataAddress_AT, .computable = true, .blkLvl = 0, });
            logging("sus","Adding global var data into vars, address: D(", s->u.v.addressOffset, ")\n");
        }
	}
}
void printVars(VariableArray* vars){
    for(u32 i = 0; i < vars->count; i++){
        Variable v = vars->arr[i];
        printf("%s(%u) comp=%s blkLvl=%u\n", ((v.addressType == StackAddress_AT) ? ("S") : ("D")), v.addressValue, ((v.computable) ? ("True") : ("False")), v.blkLvl);
    }
}
void removeBlkVars(VariableArray* vars, u32 blkLvl){
    for(u32 i = vars->count - 1; i < vars->count; i--){
        Variable *v = &vars->arr[i];
        if(v->blkLvl == blkLvl) {
            logging("susussc", "Delete var because of exiting scope level ", blkLvl, ", address: S(", v->addressValue, "), computable: ", boolToCStr(v->computable), '\n');
            VariableArrayDelete(vars, i);
        }
    }
}
void addFoncArguments(Symbol* fonc, VariableArray* vars){
    Arena foncStk;
    ArenaInit(&foncStk, NULL, stackSize);
    for(u32 i = 0; i < fonc->u.f.foncArgs.count; i++){
        TypeID type = fonc->u.f.foncArgs.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 addressValue = (u64) StackAllocAlign(&foncStk, td.size, td.align);
        VariableArrayAdd(vars, (Variable){ .addressValue = addressValue, .addressType = StackAddress_AT, .computable = true, .blkLvl = 1 });
        logging("sus", "Fonc arg into vars, address: S(", addressValue, ")\n");
    }
}
u32 instIdxToCommandIdx(CommandLine* lines, u32 commandCount, u32 instIdx){
    u32 left = 0;
    u32 right = commandCount;
    while(true){ // Binary Search
        u32 middle = (right + left) / 2;
        if(lines[middle].cmdHeadIdx == instIdx) return middle;
        if(left == right) RaiseError("invalid instIdx");
        if(lines[middle].cmdHeadIdx < instIdx) left = middle + 1;
        else right = middle;
    }
}
typedef struct idxOrError{ bool success; u32 idx; }idxOrError;
idxOrError bSearchU32Array(u32Array* arr, u32 elem){
    if (!arr->arr) return (idxOrError){ .success = false, .idx = 0 };
    u32 left = 0;
    u32 right = arr->count;
    while(true){ // Binary Search
        u32 middle = (right + left) / 2;
        if(arr->arr[middle] == elem) return (idxOrError){ .success = true, .idx = middle };
        if(left == right) return (idxOrError){ .success = false, .idx = 0 };
        if(arr->arr[middle] < elem) left = middle + 1;
        else right = middle;
    }
}
void doesInstHasSomeMarker(u32Array* idxsMarkedArr, u32 idx, char* markStr){
    idxOrError r = bSearchU32Array(idxsMarkedArr, idx);
    if(r.success){
        u32 strLen = strlen(markStr);
        for(u32 i = 0; i < strLen; i++) putchar(markStr[i]);
    }
}
typedef struct FoncSymbol{
    Symbol* sf;
    bool called;
}FoncSymbol;
ArrayDecl(FoncSymbolArray, FoncSymbol)
ArrayImpl(FoncSymbolArray, FoncSymbol)
FoncSymbol* FoncSymbolArrayGetFonc(FoncSymbolArray* fss, u32 instIdx){
    for(u32 i = 0; i < fss->count; i++){
        FoncSymbol* fs = &fss->arr[i];
        Symbol* s = fs->sf;
        if(s->u.f.fu.instIdx == instIdx) return fs;
    }
    return NULL;
}
void doesThisFoncCallAnotherFonc(FoncSymbolArray* fss, u32 instIdx){
    FoncSymbol* fs = FoncSymbolArrayGetFonc(fss, instIdx);
    Symbol* s = fs->sf;
    if(fs->called) return; // Avoid calling this infinitely in recursion cases and avoid processing it again
    fs->called = true; // Marking the fonc as called
    u32 currentIdx = s->u.f.fu.instIdx;
    while(currentIdx <= s->u.f.lastRetInstIdx){
        u32 ins = insts[currentIdx];
        if(ins == JMPT_C){
            u32 nextIdx = currentIdx + commands[ins].argsSize + 1;
            if(nextIdx < instsQnt && insts[nextIdx] == UPDATESTKF_C){
                u32 jmptArg = insts[currentIdx + 1];
                doesThisFoncCallAnotherFonc(fss, jmptArg); // Marking all called foncs
            }
        }
        currentIdx += commands[ins].argsSize + 1;
    }
}
u32 removeInsts(u32* commandCount, u32 firstCommandToRemoveIdx, u32 lastCommandToRemoveIdx){
    u32 currentIdx = firstCommandToRemoveIdx;
    u32 commandsRemoved = 0;
    while(currentIdx <= lastCommandToRemoveIdx){
        u32 ins = insts[currentIdx];
        currentIdx += commands[ins].argsSize + 1;
        commandsRemoved++;
    }
    u32 u32CountRemoved = currentIdx - firstCommandToRemoveIdx;
    u32 endIdx = lastCommandToRemoveIdx + commands[insts[lastCommandToRemoveIdx]].argsSize + 1;
    // We use memmove here because of overlapping
    memmove(&insts[firstCommandToRemoveIdx], &insts[endIdx], (instsQnt - endIdx) * sizeof(u32));
    instsQnt -= u32CountRemoved;
    (*commandCount) -= commandsRemoved;
    return u32CountRemoved;
}
void updateCode(u32 firstCommandIdx, u32 u32CountChange, u32 lastCommandIdx){
    u32 currentIdx = firstCommandIdx;
    u32 previousIdx = firstCommandIdx;
    while(currentIdx <= lastCommandIdx){
        u32 ins = insts[currentIdx];
        u32 nextIdx = currentIdx + commands[ins].argsSize + 1;
        if(ins == UPDATESTKF_C && insts[previousIdx] == MOVSV_C){ // Updating fonc calls idxs code
            insts[previousIdx + 2] += u32CountChange; // modifying MOVSV value
            u32 *jmptArg = &insts[nextIdx + 1]; // JMPT_C arg
            if(*jmptArg > firstCommandIdx){
                (*jmptArg) += u32CountChange; // modifying JMPT_C arg
            }
        } else if (ins == JMPT_C){ // Updating jumps
            if(nextIdx > instsQnt || insts[nextIdx] != UPDATESTKF_C)
                insts[currentIdx + 1] += u32CountChange;
        } else if (ins == JMP2S_C || ins == JMPS_C){
            insts[currentIdx + 2] += u32CountChange;
        }
        previousIdx = currentIdx;
        currentIdx = nextIdx;
    }
}
void updateFoncInfos(FoncSymbolArray* fss, u32 firstCommandIdx, u32 u32CountChange){
    for(u32 i = 0; i < fss->count; i++){
        Symbol* s = fss->arr[i].sf;
        if(s->u.f.lastRetInstIdx > firstCommandIdx || s->u.f.fu.instIdx > firstCommandIdx){
            s->u.f.lastRetInstIdx += u32CountChange;
            s->u.f.fu.instIdx += u32CountChange;
        }
    }
}
void updateInfoAfterCodeChange(FoncSymbolArray* fss, u32 firstCommandIdx, u32* lastCommandIdx, u32 u32CountChange){
    (*lastCommandIdx) += u32CountChange;
    entryPoint += u32CountChange; // Since main() will always be the last thing in the intermediate code
    if(instsQnt == 0) {
        (*lastCommandIdx) = 0;
    } else {
        updateCode(firstCommandIdx, u32CountChange, *lastCommandIdx);
        updateFoncInfos(fss, firstCommandIdx, u32CountChange);
    }
}
void removeCommandLines(CommandLine* lines, u32 firstIdx, u32 lastIdx, u32 commandCount){
    memmove(&lines[firstIdx], &lines[lastIdx], (commandCount - lastIdx) * sizeof(CommandLine));
}
void updateCommandLines(CommandLine* lines, u32 firstIdx, u32 commandCount, u32 u32CountChanged){
    for(u32 i = firstIdx; i < commandCount; i++) lines[i].cmdHeadIdx += u32CountChanged;
}
// NOTE: end markers are always after the lastInst inside the block/expression
void updateU32IdxsArray(u32Array* us, u32 firstCommandToRemoveIdx, u32 lastCommandToRemoveIdx, u32 u32CountChanged){
    for(u32 i = 0; i < us->count; i++){
        u32 thisU32 = us->arr[i];
        if(thisU32 >= firstCommandToRemoveIdx && thisU32 <= lastCommandToRemoveIdx){
            memmove(&us->arr[i], &us->arr[i + 1], (us->count - i + 1) * sizeof(u32));
            us->count--;
            i--;
        } else if(thisU32 > lastCommandToRemoveIdx){
            us->arr[i] += u32CountChanged;
        }
    }
}
Symbol* findThisFonc(FoncSymbolArray* fss, u32 currentIdx){
    Symbol* fonc = NULL;
    if(entryPoint == currentIdx) fonc = hashStrG("main");
    else fonc = FoncSymbolArrayGetFonc(fss, currentIdx)->sf;
    if(!fonc) RaiseError("fonc not found, what");
    return fonc;
}
void removeUnusedIntermediateCode(FoncSymbolArray* fss, u32* commandCount, u32* lastCommandIdx, u32Array* startBlockIdxs, u32Array* endBlockIdxs, u32Array* expressionEndIdxs){
    {
        u32 currentIdx = entryPoint;
        while(currentIdx <= (*lastCommandIdx)){
            u32 ins = insts[currentIdx];
            if(ins == JMPT_C){
                u32 nextIdx = currentIdx + commands[JMPT_C].argsSize + 1;
                if(nextIdx < instsQnt && insts[nextIdx] == UPDATESTKF_C){
                    u32 jmptArg = insts[currentIdx + 1];
                    doesThisFoncCallAnotherFonc(fss, jmptArg); // Marking all called foncs
                }
            }
            currentIdx += commands[ins].argsSize + 1;
        }
    }
    // NOTE: JMPT_C, when calling a user-made fonc, will always have an arg that is less than its commandIdx
    // (because the fonc must be defined before called)
    for(u32 i = 0; i < fss->count; i++){
        FoncSymbol* fs = &fss->arr[i];
        if(!fs->called){
            FoncInfo *f = &fs->sf->u.f;
            u32 firstCommandToRemoveIdx = f->fu.callIdx;
            u32 lastCommandToRemoveIdx = f->lastRetInstIdx;
            u32 u32CountRemoved = removeInsts(commandCount, firstCommandToRemoveIdx, lastCommandToRemoveIdx);
            updateU32IdxsArray(startBlockIdxs, firstCommandToRemoveIdx, lastCommandToRemoveIdx, -u32CountRemoved);
            updateU32IdxsArray(endBlockIdxs, firstCommandToRemoveIdx, lastCommandToRemoveIdx, -u32CountRemoved);
            updateU32IdxsArray(expressionEndIdxs, firstCommandToRemoveIdx, lastCommandToRemoveIdx, -u32CountRemoved);
            if(startBlockIdxs->count != endBlockIdxs->count){ // Se isso acontecer eu provavelmente errei em algum detalhe no updateU32IdxsArray
                printf("\n%u != %u\n", startBlockIdxs->count, endBlockIdxs->count);
                sodassert(false);
            }
            updateInfoAfterCodeChange(fss, firstCommandToRemoveIdx, lastCommandIdx, -u32CountRemoved);
            (*fs->sf) = (Symbol){ 0 };
            FoncSymbolArrayDelete(fss, i);
            --i; // 'Delete' puts the last element on i, so we need to go back so this fonc can be analyzed
        }
    }
}
typedef struct ivfctRet{ bool yes; u32 typeIdx; }ivfctRet;
ivfctRet isVarOfCompostType(Symbol* scope, u32 addressValue, u8 addressType){
    if (addressType == DataAddress_AT) {
        return (ivfctRet) { .yes = false };
    }
    u32 thisScopeIdx = scope - symbolTable;
    for(u32 i = 0; i < symbolTableSize; i++){
        Symbol* sym = &symbolTable[i];
        if (sym->type != VAR_ID) continue;
        if (sym->u.v.addressOffset != addressValue) continue;
        if (sym->scopeSymbolIdx != thisScopeIdx) continue;
        if (sym->u.v.pointerLevel != 0) continue;
        Symbol* typeSym = &symbolTable[sym->u.v.typeIdx];
        if (!typeSym->u.t.types.arr) continue;
        return (ivfctRet){ .yes = true, .typeIdx = sym->u.v.typeIdx };
    }
    return (ivfctRet){ .yes = false };
}
void uncompVarFields(VariableArray* vars, Symbol* scope, Variable* var, u32 typeIdx){
    Symbol* typeSym = &symbolTable[typeIdx];
    Arena typeStk;
    ArenaInit(&typeStk, NULL, stackSize);
    for (u32 i = 0; i < typeSym->u.t.types.count; i++){
        TypeID type = typeSym->u.t.types.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 fieldAddressValue = (u64) StackAllocAlign(&typeStk, td.size, td.align);
        VariableOrNot v = VariableArrayContains(vars, fieldAddressValue + var->addressValue, StackAddress_AT);
        if (!v.success){
            // comp true only to set it to false down below
            VariableArrayAdd(vars, (Variable){ .addressValue = fieldAddressValue + var->addressValue, .addressType = StackAddress_AT, .computable = true, .blkLvl = var->blkLvl });
            v.vIdx = vars->count - 1;
        }
        logging("sus", "Field var at S(", vars->arr[v.vIdx], ") is now uncomp\n");
        uncompAVar(vars, scope, &vars->arr[v.vIdx]);
    }
}
// NOTE: this algorithm dirts the whole type even if you just send the first arg of the type (since its the same address)
// to differentiate you must check whether it was used MOVADDS to get the address of the head of the type or if the whole type
// was moved (by checking if MOVSS has the size of the type) -> too much work for now. Its is a feature then. :P
void uncompAVar(VariableArray* vars, Symbol* scope, Variable* var){
    if (!var->computable) return;
    var->computable = false;
    ivfctRet ret = isVarOfCompostType(scope, var->addressValue, var->addressType);
    if (!ret.yes) return;
    logging("sus", "Var at S(", var->addressValue, ") is of compost type, propagate filth to its fields MUAHAHA\n");
    uncompVarFields(vars, scope, var, ret.typeIdx);
}
bool isVarGlobalArrayConst(Variable* var){
    for (u32 i = 0; i < symbolTableSize; i++){
        Symbol* s = &symbolTable[i];
        if (s->type != VAR_ID) continue;
        if (!s->u.v.onData) continue;
        if (s->u.v.pointerLevel == 0) continue;
        if (s->u.v.addressOffset == 0) continue; // NULL is the only exception
        if (s->u.v.addressOffset != var->addressValue) continue;
        return true;
    }
    return false;
}
void updateArgsVariableArrayData(Symbol* scope, FoncSymbolArray* fss, Symbol* fonc, VariableArray* vars, CommandLine* lines, u8 foncComp, u32 initialStkF, u32 commandIdx, u32 currentBlkLvl, bool skipFirstUpdate);
// Given a stack addressValue that has touched uncomp ground at commandIdx in currentBlkLvl propagate the filth through commands that filled him in the first place
void propagateUncomp(Symbol* scope, FoncSymbolArray* fss, VariableArray* vars, CommandLine* lines, u32 commandIdx, u32 currentBlkLvl, u32 addressValue, bool deepSearchSpecialCase){
    u32 cmdIdx = commandIdx;
    if (cmdIdx == 0) return; // to avoid a bug when we just have a CALL_C as the first command
    while (true){
        --cmdIdx;
        u32 inst = insts[lines[cmdIdx].cmdHeadIdx];
        u32 firstArg = insts[lines[cmdIdx].cmdHeadIdx + 1];
        u32 secondArg = insts[lines[cmdIdx].cmdHeadIdx + 2];
        if (inst == MOVSV_C && firstArg == addressValue){
            logging("sus", "Arg at S(", addressValue, ") was filled with a constant, no need to propagate filth\n");
            break;
        }
        if (inst == MOVSD_C && firstArg == addressValue){
            VariableOrNot v2 = VariableArrayContains(vars, secondArg, DataAddress_AT);
            if (!v2.success || !isVarGlobalArrayConst(&vars->arr[v2.vIdx])) {
                logging("sus", "Arg at S(", addressValue, ") was filled with a constant, no need to propagate filth\n");
                break;
            }
            // Global Array Consts can get uncomp
            uncompAVar(vars,  scope, &vars->arr[v2.vIdx]);
            break;
        }
        if ((inst == MOVSS_C || inst == MOVADDS_C || inst == MOVACCESSINGADDSS_C) && firstArg == addressValue){
            VariableOrNot v2 = VariableArrayContains(vars, secondArg, StackAddress_AT);
            if (!v2.success) {
                VariableArrayAdd(vars, (Variable){ .addressValue = secondArg, .addressType = StackAddress_AT, .computable = true, .blkLvl = 1 }); // comp true only to set it to false down below
                v2.vIdx = vars->count - 1;
            }
            //todo we got a "problem" where dirty addresses used only for pointerArithmetic and pointerIncrement
            //todo are maintaining their data on vars array when they should be deleted after used
            //todo again, this isnt a problem per say because we are going to run until a noncomp
            //todo so that doesnt affect us but for completion maybe I could correct it
            logging("susus", "Arg at S(", addressValue, ") was filled with var data (or var address) at S(", vars->arr[v2.vIdx].addressValue, ") now it is uncomp as well :/\n");
            uncompAVar(vars, scope, &vars->arr[v2.vIdx]);
            if (inst == MOVACCESSINGADDSS_C || deepSearchSpecialCase){
                propagateUncomp(scope, fss, vars, lines, cmdIdx, currentBlkLvl, secondArg, false);
            }
            break;
        }
        if (inst == CALL_C && secondArg == addressValue){
            FoncDef fd = fArr[firstArg];
            Symbol* fonc = hashStrG(fd.foncName);
            logging("sus", "Arg at S(", addressValue, ") was filled with a primitive fonc call :o, propagating filth through their args >-D\n");
            updateArgsVariableArrayData(scope, fss, fonc, vars, lines, false, addressValue, cmdIdx, currentBlkLvl, true);
            break;
        }
        if (inst == UPDATESTKF_C && firstArg == -addressValue){ // The negative number because remember that we are finding the updatestkf from below
            --cmdIdx; // jmpt
            u32 foncInstIdx = insts[lines[cmdIdx].cmdHeadIdx + 1];
            Symbol* thisFonc = FoncSymbolArrayGetFonc(fss, foncInstIdx)->sf;
            --cmdIdx; // updatestk
            --cmdIdx; // movsv
            logging("sus", "Arg at S(", addressValue, ") was filled with a user-made fonc call :o, propagating filth through their args >-D\n");
            updateArgsVariableArrayData(scope, fss, thisFonc, vars, lines, false, addressValue, cmdIdx, currentBlkLvl, true);
            break;  // Added this break without testing... but I think logically it should be here 
                    // (maybe in my tests I never passed through this branch)
        }
        if (cmdIdx == 0) {
            logging("sus", "Arg at S(", addressValue, ") wasnt found :o\n");
            break; // didnt found the variable
        }
    }
}
void updateArgsVariableArrayData(Symbol* scope, FoncSymbolArray* fss, Symbol* fonc, VariableArray* vars, CommandLine* lines, u8 foncComp, u32 initialStkF, u32 commandIdx, u32 currentBlkLvl, bool skipFirstUpdate){
    strToCStr(foncCStr, fonc->name, fonc->nameLen);
    logging("ssc", "Updating args vars data for fonc ", foncCStr, '\n');
    Arena foncStk = { 0 };
    ArenaInit(&foncStk, NULL, stackSize);
    StackAllocAlign(&foncStk, initialStkF, 1);
    for(u32 i = 0; i < fonc->u.f.foncArgs.count; i++){
        TypeID type = fonc->u.f.foncArgs.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 addressValue = (u64) StackAllocAlign(&foncStk, td.size, td.align);
        VariableOrNot v = VariableArrayContains(vars, addressValue, StackAddress_AT);
        if (!skipFirstUpdate){
            if (fonc->u.f.returns && i == 0) {
                // We are also pushing the return variable info to the array
                if (!v.success){
                    logging("susssuc", "Pushing ret var info, address: S(", addressValue, "), comp: ", boolToCStr(foncComp), ", blkLvl: ", currentBlkLvl, '\n');
                    VariableArrayAdd(vars, (Variable){ .addressValue = addressValue, .addressType = StackAddress_AT, .computable = foncComp, .blkLvl = currentBlkLvl });
                } else {
                    // This happens when there was a stack address that actually got popped and this one overwrites it.
                    // I don't know of a way to detect when an address got popped before this.
                    // Edit: Now I know: at the start of the exp you see if any of the addresses of this one exp are inside the symbolTable as a variable
                    // if there isnt you must vanish all data var info that was created in the exp. Doing this is unnecessary work though since this here
                    // already works
                    logging("susssuc", "Pushing ret var info (overwrite case), address: S(", addressValue, "), comp: ", 
                        boolToCStr(foncComp), ", blkLvl: ", currentBlkLvl, '\n');
                    vars->arr[v.vIdx] = (Variable){ .addressValue = addressValue, .addressType = StackAddress_AT, .computable = foncComp, .blkLvl = currentBlkLvl };
                }
                continue;
            }
            logging("susssuc", "Removing arg info, address: S(", vars->arr[v.vIdx].addressValue, "), comp: ", 
                boolToCStr(vars->arr[v.vIdx].computable), ", blkLvl: ", vars->arr[v.vIdx].blkLvl, '\n');
            VariableArrayDelete(vars, v.vIdx); // Args wont be used anymore
        }
        if (fonc->u.f.returns && i == 0) continue;
        if (!foncComp){ // propagating the incomputability to the variables used in the fonc
            bool deepSearch = false;
            if (fonc == hashStrG("pointerIncrement_") && i == 1)
                deepSearch = true;
            propagateUncomp(scope, fss, vars, lines, commandIdx, currentBlkLvl, addressValue, deepSearch);
        }
    }
    logging("ssc", "Finished updating args vars data for fonc ", foncCStr, '\n');
}
void printInstructions2(FoncSymbolArray* fss, CommandLine* lines, u32Array* startBlockIdxs, u32Array* endBlockIdxs, u32Array* expressionEndIdxs, u32 commandCount, u32 entryPoint, u32 instCount, u32* insts){
    printf("\nEntry Point: %u\n", entryPoint);
    u32 i = 0;
    u32 cmdIdx = 0;
    while (i < instCount){
        u32 ins = insts[i];
        PrimitiveCommandInfo command = commands[ins];
        printCommandIdx(cmdIdx);
        u32 charsCount = printInst(insts, i);
        while(charsCount < 49){
            putchar(' ');
            charsCount++;
        }
        u8 comp = lines[cmdIdx].computable;
        char* compStr = "Comp";
        char* notCompStr = "Not-Comp";
        charsCount += printf(" %s", ((comp) ? (compStr) : (notCompStr)));
        u32 highestLenHere = __max(strlen(compStr), strlen(notCompStr));
        u32 space = 49 + highestLenHere + 1;
        while(charsCount < space){
            putchar(' ');
            charsCount++;
        }
        char* stFn = " startFonc";
        char* eFn = " endFonc";
        // u32 highestLenHere2 = __max(strlen(stFn), strlen(eFn));
        for(u32 j = 0; j < fss->count; j++){
            FoncInfo *f = &fss->arr[j].sf->u.f;
            if(i == f->fu.callIdx)
                for(u32 k = 0; k < strlen(stFn); k++) putchar(stFn[k]);
            if(i == f->lastRetInstIdx)
                for(u32 k = 0; k < strlen(eFn); k++) putchar(eFn[k]);
        }
        doesInstHasSomeMarker(startBlockIdxs, i, " startBlk");
        doesInstHasSomeMarker(endBlockIdxs, i, " endBlk");
        doesInstHasSomeMarker(expressionEndIdxs, i, " endExp");
        i += command.argsSize + 1;
        cmdIdx++;
        putchar('\n');
    }
    putchar('\n');
}
u8 checkFoncCompBasedOnItsArgs(Symbol* fonc, VariableArray* vars, u32 initialStkF, u8 foncComp){
    Arena foncStk = { 0 };
    ArenaInit(&foncStk, NULL, stackSize);
    StackAllocAlign(&foncStk, initialStkF, 1);
    for(u32 i = 0; i < fonc->u.f.foncArgs.count; i++){
        TypeID type = fonc->u.f.foncArgs.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 addressValue = (u64) StackAllocAlign(&foncStk, td.size, td.align);
        VariableOrNot v = VariableArrayContains(vars, addressValue, StackAddress_AT);
        if (fonc->u.f.returns && i == 0){
            continue;
        }
        if (foncComp){
            if (!v.success) RaiseError("i suppose this doesnt happen");
            if (!vars->arr[v.vIdx].computable)
                return false;
        } else break;
    }
    strToCStr(foncCStr, fonc->name, fonc->nameLen);
    char* logCompMsg = " is computable based on it and/or its args\n";
    if (!foncComp) logCompMsg = " is not computable based on it and/or its args\n";
    logging("sss", "Fonc ", foncCStr, logCompMsg);
    return foncComp;
}
//* theoretically theres the case (which cant happen here because we cant create foncs without definition rn) 
//* where in order to see if X fonc is comp Y fonc must be set first 
//* (since there is a call to Y inside X) but then Y also calls X inside...
//* theoretically also there might be some cases that may be uncomp but we are passing as comp 
//* (because we are not analysing the memory space but addresses being pointed by) 
//* or cases that are comp and we are passing as uncomp
//* because of the lack of analysis inside foncs as to how the value/pointer passed is being used
// Analyses the instruction in the currentIdx and moves cmdIdx forward
u8 analyseInst(Symbol* scope, FoncSymbolArray* fss, CommandLine* lines, VariableArray* vars, u32 currentIdx, u32 *cmdIdx, u32 currentBlkLvl){
    u32 commandIdx = *cmdIdx;
    logging("sus", "Analysis of instruction ", commandIdx, ":\n");
    u32 ins = insts[currentIdx];
    u8 comp = true;
    char* logCommandMsg = commands[ins].name;
    logging("ssc", "Found ", logCommandMsg, '\n');
    if (ins == UPDATESTKF_C){
        // This is the "variable" that you cant access because its the instIdx to go back to after the fonc is over
        u32 movsvInstIdxVar = insts[lines[commandIdx - 1].cmdHeadIdx + 1];
        VariableOrNot v = VariableArrayContains(vars, movsvInstIdxVar, StackAddress_AT);
        sodassert(v.success);
        logging("sus", "Deleted movsvInstIdxVar at S(", vars->arr[v.vIdx].addressValue, ")\n");
        VariableArrayDelete(vars, v.vIdx);
        u32 foncInstIdx = insts[lines[commandIdx + 1].cmdHeadIdx + 1]; // jmpt arg
        Symbol* thisFonc = FoncSymbolArrayGetFonc(fss, foncInstIdx)->sf;
        sodassert(thisFonc);
        u32 stkf = insts[currentIdx + 1];
        comp = checkFoncCompBasedOnItsArgs(thisFonc, vars, stkf, thisFonc->u.f.computable);
        updateArgsVariableArrayData(scope, fss, thisFonc, vars, lines, comp, stkf, commandIdx - 1, currentBlkLvl, false);
        logging("sussc", "Instruction ", commandIdx - 1, " computability: ", boolToCStr(comp), '\n');
        lines[commandIdx - 1].computable = comp;    // MOVSV_C
        logging("sussc", "Instruction ", commandIdx, " computability: ", boolToCStr(comp), '\n');
        lines[commandIdx++].computable = comp;      // UPDATESTKF_C
        logging("sussc", "Instruction ", commandIdx, " computability: ", boolToCStr(comp), '\n');
        lines[commandIdx++].computable = comp;      // JMPT_C
        logging("sussc", "Instruction ", commandIdx, " computability: ", boolToCStr(comp), '\n');
    } else if (ins == MOVSS_C || ins == MOVADDS_C || ins == MOVSD_C || ins == MOVACCESSINGADDSS_C){
        u8 addressType = StackAddress_AT;
        if (ins == MOVSD_C)
            addressType = DataAddress_AT;
        u32 rightOperandValue = insts[currentIdx + 2];
        u32 leftOperandValue = insts[currentIdx + 1];
        VariableOrNot v = VariableArrayContains(vars, rightOperandValue, addressType);
        if (!v.success) comp = true; // For constants (MOVSD) that we dont keep in symbol table
        else {
            Variable* var = &vars->arr[v.vIdx];
            comp = var->computable;
            if (comp == true){
                ivfctRet ret = isVarOfCompostType(scope, var->addressValue, var->addressType);
                if (ret.yes){ // If a field is uncomp the whole type will be as well
                    Symbol* typeSym = &symbolTable[ret.typeIdx];
                    bool foundDirtyField = false;
                    Arena typeStk;
                    ArenaInit(&typeStk, NULL, stackSize);
                    for (u32 i = 0; i < typeSym->u.t.types.count; i++){
                        TypeID type = typeSym->u.t.types.arr[i].t;
                        TypeDimensions td = getTypeDimensions(type);
                        u32 fieldAddressValue = (u64) StackAllocAlign(&typeStk, td.size, td.align);
                        VariableOrNot v3 = VariableArrayContains(vars, fieldAddressValue + var->addressValue, StackAddress_AT);
                        if (v3.success && !vars->arr[v3.vIdx].computable){
                            foundDirtyField = true;
                            break;
                        }
                    }
                    if (foundDirtyField){
                        logging("sus", "Var at S(", var->addressValue, ") is of compost type with a dirty field, propagating filth through whole type MUAHAHA\n");
                        uncompVarFields(vars, scope, var, ret.typeIdx);
                        //todo the above fonc may dirt the whole type two times, not a big problem though
                        comp = false;
                    }
                }
            }
        }
        VariableOrNot v2 = VariableArrayContains(vars, leftOperandValue, addressType);
        if (v2.success && !vars->arr[v2.vIdx].computable){
            comp = false;
        }
        newVariableInWorkspaceLeftOperand(scope, vars, currentIdx, comp, currentBlkLvl);
    } else if (ins == MOVSV_C){
        newVariableInWorkspaceLeftOperand(scope, vars, currentIdx, comp, currentBlkLvl);
    } else if (ins == JMPS_C || ins == JMP2S_C){
        u32 leftOperandValue = insts[currentIdx + 1];
        VariableOrNot v = VariableArrayContains(vars, leftOperandValue, StackAddress_AT);
        sodassert(v.success); // It MUST be something declared -> if gives error means i found the bug when you are using a var declared inside a blk in an external blk
        comp = vars->arr[v.vIdx].computable;
        logging("susssuc", "Removing arg info, address: S(", vars->arr[v.vIdx].addressValue, "), comp: ", 
                boolToCStr(vars->arr[v.vIdx].computable), ", blkLvl: ", vars->arr[v.vIdx].blkLvl, '\n');
        VariableArrayDelete(vars, v.vIdx);
    } else if (ins == RET_C || ins == JMPT_C || ins == DONOTHING_C){
    } else if (ins == CALL_C){
        u32 firstArg = insts[currentIdx + 1]; // foncID called
        u32 secondArg = insts[currentIdx + 2]; // initialStkF
        FoncDef fd = fArr[firstArg];
        Symbol* fonc = hashStrG(fd.foncName);
        comp = checkFoncCompBasedOnItsArgs(fonc, vars, secondArg, fd.computable);
        updateArgsVariableArrayData(scope, fss, fonc, vars, lines, comp, secondArg, commandIdx, currentBlkLvl, false);
    } else if (ins == ACCESSINGADDMOVSS_C){ // NOTE: Appears when setting a value into a pointer that was calculated using arr access operator
        u32 rightOperandValue = insts[currentIdx + 2];
        VariableOrNot v = VariableArrayContains(vars, rightOperandValue, StackAddress_AT);
        sodassert(v.success); // It MUST be something declared -> if gives error means i found the bug when you are using a var declared inside a blk in an external blk
        u8 rightOperandComp = vars->arr[v.vIdx].computable;
        u32 leftOperandValue = insts[currentIdx + 1];
        VariableOrNot v2 = VariableArrayContains(vars, leftOperandValue, StackAddress_AT);
        sodassert(v2.success); // It MUST be something declared -> if gives error means i found the bug when you are using a var declared inside a blk in an external blk
        u8 leftOperandComp = vars->arr[v2.vIdx].computable;
        if (!rightOperandComp || !leftOperandComp) comp = false;
        if (!rightOperandComp && leftOperandComp){
            logging("suc", "Propagating uncomp through address of left operand of AccessingMovSS, ", leftOperandValue, '\n');
            propagateUncomp(scope, fss, vars, lines, commandIdx, currentBlkLvl, leftOperandValue, false);
        }
        if (rightOperandComp && !leftOperandComp){
            logging("suc", "Propagating uncomp through address of right operand of AccessingMovSS, ", rightOperandValue, '\n');
            propagateUncomp(scope, fss, vars, lines, commandIdx, currentBlkLvl, rightOperandValue, false);
        }
        logging("susssuc", "Removing arg info, address: S(", vars->arr[v.vIdx].addressValue, "), comp: ", 
                boolToCStr(vars->arr[v.vIdx].computable), ", blkLvl: ", vars->arr[v.vIdx].blkLvl, '\n');
        logging("susssuc", "Removing arg info, address: S(", vars->arr[v2.vIdx].addressValue, "), comp: ", 
                boolToCStr(vars->arr[v2.vIdx].computable), ", blkLvl: ", vars->arr[v2.vIdx].blkLvl, '\n');
        VariableArrayDelete(vars, v.vIdx);
        //todo actually i dont like this, if one of these is the last one their index will be changed and
        //todo it will bug out -> every delete should be one time only and for the next one you should search
        //todo for the variable again
        VariableArrayDelete(vars, v2.vIdx);
    } else raiseDestruction(NULL, "Faltou implementar algo?");
    lines[commandIdx++].computable = comp;
    if (ins != UPDATESTKF_C)
        logging("sussc", "Instruction ", *cmdIdx, " computability: ", boolToCStr(comp), '\n');
    *cmdIdx = commandIdx;
    return comp;
}
u8 analyseBlk(Symbol* scope, u32Array* startBlockIdxs, u32Array* endBlockIdxs, FoncSymbolArray* fss, VariableArray* vars, CommandLine* lines, u32* currentIdx, u32* commandIdx, u32 commandCount, u32 currentBlkLvl, u32 startIdx){
    u8 compBlk = true;
    logging("suc", "Started analysing new scope, level: ", currentBlkLvl, '\n');
    while(true){
        if(*currentIdx != startIdx){
            idxOrError ioe = bSearchU32Array(startBlockIdxs, *currentIdx);
            if(ioe.success) {
                u8 comp = analyseBlk(scope, startBlockIdxs, endBlockIdxs, fss, vars, lines, currentIdx, commandIdx, commandCount, currentBlkLvl + 1, *currentIdx);
                if (!comp) {
                    compBlk = false;
                }
                continue;
            }
        }
        u8 comp = analyseInst(scope, fss, lines, vars, *currentIdx, commandIdx, currentBlkLvl);
        if (!comp) {
            compBlk = false;
        }
        if(*commandIdx >= commandCount) break;
        (*currentIdx) = lines[*commandIdx].cmdHeadIdx;
        u32 previousIdx = lines[(*commandIdx) - 1].cmdHeadIdx;
        idxOrError ioe = bSearchU32Array(endBlockIdxs, previousIdx);
        if(ioe.success){
            removeBlkVars(vars, currentBlkLvl);
            u32 startCmdIdx = instIdxToCommandIdx(lines, commandCount, startIdx);
            u32 endCmdIdx = instIdxToCommandIdx(lines, commandCount, previousIdx);
            if (!compBlk){
                logging("sususus", "Uncomputable scope level ", currentBlkLvl, ", making lines ", startCmdIdx, " to ", endCmdIdx, "uncomputable as well\n");
                for(u32 i = startCmdIdx; i <= endCmdIdx; i++){
                    lines[i].computable = false;
                    u32 ins = insts[lines[i].cmdHeadIdx];
                    if (ins == MOVSS_C || ins == MOVSD_C || ins == MOVSV_C){
                        u32 firstArg = insts[lines[i].cmdHeadIdx + 1];
                        VariableOrNot v = VariableArrayContains(vars, firstArg, StackAddress_AT);
                        if(v.success && vars->arr[v.vIdx].blkLvl < currentBlkLvl){
                            vars->arr[v.vIdx].computable = false;
                            logging("sus", "Making var uncomp because of scope uncomp, address: S(", vars->arr[v.vIdx].addressValue, ")\n");
                        }
                    }
                }
            }
            break;
        }
    }
    logging("sussc", "Exited scope level", currentBlkLvl, ", comp: ", boolToCStr(compBlk), '\n');
    return compBlk;
}
// Analyses the fonc in the currentIdx and moves it forward
void analyseFonc(u32Array* startBlockIdxs, u32Array* endBlockIdxs, FoncSymbolArray* fss, VariableArray* vars, CommandLine* lines, u32* currentIdx, u32* commandIdx, u32 lastCommandIdx, u32 commandCount){
    u32 currentBlkLvl = 1;
    Symbol* fonc = findThisFonc(fss, *currentIdx);
    strToCStr(foncCStr, fonc->name, fonc->nameLen);
    fonc->u.f.computable = true; // We suppose the fonc is computable so that we can deal with recursion
    u32 lastRetInstIdx = fonc->u.f.lastRetInstIdx;
    if(fonc == hashStrG("main")) lastRetInstIdx = lastCommandIdx;
    logging("sssuc","Analysing fonc, name: ", foncCStr, ", lastRetInstIdx: ", lastRetInstIdx, '\n');
    addFoncArguments(fonc, vars);
    // printVars(vars);
    // putchar('-');
    // putchar('-');
    // putchar('-');
    // putchar('\n');
    while(*currentIdx <= lastRetInstIdx){
        idxOrError ioe = bSearchU32Array(startBlockIdxs, *currentIdx);
        if(ioe.success) {
            u8 comp = analyseBlk(fonc, startBlockIdxs, endBlockIdxs, fss, vars, lines, currentIdx, commandIdx, commandCount, currentBlkLvl + 1, *currentIdx);
            if (!comp) {
                fonc->u.f.computable = false;
            }
            continue;
        }
        u8 comp = analyseInst(fonc, fss, lines, vars, *currentIdx, commandIdx, currentBlkLvl);
        if (!comp) {
            fonc->u.f.computable = false;
        }
        if (*commandIdx >= commandCount) break;
        (*currentIdx) = lines[*commandIdx].cmdHeadIdx;
    }
    // printVars(vars);
    removeBlkVars(vars, 1);
    logging("ssssc", "Exited fonc ", foncCStr, ", comp: ", boolToCStr(fonc->u.f.computable), '\n');
}
typedef struct ArrayData{
    u32 arraySize;
    // MovAddS special case check in returns
    u8 setByMovAddS;
    u32 movAddSValue;
    // Extra data:
    u8 extraDataEnabled;
    u32 arrayInfoExtraIdx;
}ArrayData;
typedef struct ArrayInfoEx{
    u32 pointerOffset;
    ArrayData ad;
}ArrayInfoEx;
ArrayDecl(ArrayInfoExArray, ArrayInfoEx)
ArrayImpl(ArrayInfoExArray, ArrayInfoEx)
ArrayDecl(ArrayInfoExMatrix, ArrayInfoExArray)
ArrayImpl(ArrayInfoExMatrix, ArrayInfoExArray)
typedef struct ArrayInfo{
    u32 scopeLevel;
    u32 pointerAddress;
    u8 pointerType;
    u8 nextAccessGoesToExtra;

    ArrayData ad;
}ArrayInfo;
ArrayDecl(ArrayInfoArray, ArrayInfo)
ArrayImpl(ArrayInfoArray, ArrayInfo)
typedef struct aiacRet{ bool success; u32 idx; }aiacRet;
aiacRet ArrayInfoArrayContains(ArrayInfoArray* aias, u8 pointerType, u32 pointerAddress, u32 scopeLevel){
    // Special NULL case
    if (pointerAddress == 0 && pointerType == DataAddress_AT){
        for (u32 i = 0; i < aias->count; i++){
            ArrayInfo* ai = &aias->arr[i];
            if (ai->pointerAddress == 0 && ai->pointerType == DataAddress_AT){
                return (aiacRet){ .success = true, .idx = i };
            }
        }
        return (aiacRet){ .success = false };
    }
    for (u32 i = 0; i < aias->count; i++){
        ArrayInfo* ai = &aias->arr[i];
        if (ai->scopeLevel == scopeLevel && ai->pointerType == pointerType && ai->pointerAddress == pointerAddress){
            return (aiacRet){ .success = true, .idx = i };
        }
    }
    return (aiacRet){ .success = false };
}
ArrayData* getArrayDataForThisArg(ArrayInfoExMatrix* aiems, ArrayInfoArray* scopeInfo, CommandLine* lines, u32 commandCount, u32 instIdx, u32 argAddress, u32 scopeLevel){
    u32 cmdIdx = instIdxToCommandIdx(lines, commandCount, instIdx);
    while (true){
        --cmdIdx;
        u32 inst = insts[lines[cmdIdx].cmdHeadIdx];
        u32 firstArg = insts[lines[cmdIdx].cmdHeadIdx + 1];
        u32 secondArg = insts[lines[cmdIdx].cmdHeadIdx + 2];
        if ((inst == MOVSD_C || inst == MOVSS_C) && firstArg == argAddress){
            u8 thisPointerType = StackAddress_AT;
            if (inst == MOVSD_C) thisPointerType = DataAddress_AT;
            aiacRet ret = ArrayInfoArrayContains(scopeInfo, thisPointerType, secondArg, scopeLevel);
            if (!ret.success){
                return NULL;
            }
            return &scopeInfo->arr[ret.idx].ad;
        }
        if (inst == MOVACCESSINGADDSS_C && firstArg == argAddress){
            aiacRet ret = ArrayInfoArrayContains(scopeInfo, StackAddress_AT, firstArg, scopeLevel);
            if (!ret.success){
                return NULL;
            }
            ArrayInfo* ai = &scopeInfo->arr[ret.idx];
            if (ai->nextAccessGoesToExtra){
                // NOTE: this is important, it always takes the first one, this is the basis
                // for the algorithm/logic that its in 'CALL_C ptrIncrementFIdx'
                return &aiems->arr[ai->ad.arrayInfoExtraIdx].arr[0].ad;
            }
            return &ai->ad; // In theory, I dont think the code will ever reach this statement
        }
        if (cmdIdx == 0){
            logging("s", "Couldnt find the command for setting an array info\n");
            return NULL;
        }
    }
    return NULL; // In theory, I dont think the code will ever reach this statement
}
ivfctRet isVarOfCompostTypeForThisArg(u32Array* expressionEndIdxs, Symbol* scope, CommandLine* lines, u32 commandCount, u32 instIdx, u32 argAddress){
    u32 cmdIdx = instIdxToCommandIdx(lines, commandCount, instIdx);
    while (true){
        --cmdIdx;
        u32 inst = insts[lines[cmdIdx].cmdHeadIdx];
        u32 firstArg = insts[lines[cmdIdx].cmdHeadIdx + 1];
        u32 secondArg = insts[lines[cmdIdx].cmdHeadIdx + 2];
        if ((inst == MOVSD_C || inst == MOVSS_C || inst == MOVACCESSINGADDSS_C || inst == MOVADDS_C) && firstArg == argAddress){
            u8 thisPointerType = StackAddress_AT;
            if (inst == MOVSD_C) thisPointerType = DataAddress_AT;
            ivfctRet ret = isVarOfCompostType(scope, secondArg, thisPointerType);
            return ret;
        }
        //todo in these foncs that go back you should rly stop like this:
        idxOrError r = bSearchU32Array(expressionEndIdxs, lines[cmdIdx].cmdHeadIdx);
        if (r.success || cmdIdx == 0){
            logging("s", "Couldnt find the command for setting an arg\n");
            return (ivfctRet){ .yes = false, };
        }
    }
    return (ivfctRet){ .yes = false, };
}
bool isThisCallUsingIndexGuarantee(CommandLine* lines, u32 commandCount, u32 instIdx, u32 firstArgAddress, u32 indexGuaranteeFIdx){
    u32 cmdIdx = instIdxToCommandIdx(lines, commandCount, instIdx);
    while (true) {
        --cmdIdx;
        u32 inst = insts[lines[cmdIdx].cmdHeadIdx];
        u32 firstArg = insts[lines[cmdIdx].cmdHeadIdx + 1];
        u32 secondArg = insts[lines[cmdIdx].cmdHeadIdx + 2];
        if ((inst == MOVSD_C || inst == MOVSS_C) && firstArg == firstArgAddress){
            return false;
        }
        if (inst == CALL_C && firstArg == indexGuaranteeFIdx && secondArg == firstArgAddress + 4){
            return true;
        }
        if (cmdIdx == 0){
            logging("s", "Couldnt find the command for setting the index nor pointer arg in pointerArithmetic function call\n");
            return false;
        }
    }
    return false;
}
ArrayInfo* addArrayInfo(ArrayInfoArray* aia, u8 pointerType, u32 pointerAddress, u32 scopeLevel, ArrayData arrayData, u8 goesToExtra){
    aiacRet ret = ArrayInfoArrayContains(aia, pointerType, pointerAddress, scopeLevel);
    char* thisLogMsg = "Adding";
    ArrayInfo newInfo = {
        .scopeLevel = scopeLevel,
        .pointerType = pointerType,
        .pointerAddress = pointerAddress,
        .nextAccessGoesToExtra = goesToExtra,
        .ad = arrayData,
    };
    if (ret.success){
        thisLogMsg = "Overwriting";
        aia->arr[ret.idx] = newInfo;
    } else {
        ArrayInfoArrayAdd(aia, newInfo);
        ret.idx = aia->count - 1;
    }
    char* logmsg2 = "";
    if (newInfo.ad.extraDataEnabled) logmsg2 = ", with extra inside";
    logging("ssususssc", thisLogMsg, " arrayInfo, address: S(", pointerAddress, "), arraySize: ", 
        newInfo.ad.arraySize, ", gte: ", boolToCStr(newInfo.nextAccessGoesToExtra), logmsg2, '\n');
    return &aia->arr[ret.idx];
}
void removeArrayInfoFieldByField(ArrayInfoArray* aias, u32 typeIdx, u32 typeAddress, u32 scopeLevel){
    Symbol* typeSym = &symbolTable[typeIdx];
    Arena typeStk;
    ArenaInit(&typeStk, NULL, stackSize);
    for (u32 i = 0; i < typeSym->u.t.types.count; i++){
        TypeID type = typeSym->u.t.types.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 fieldAddressValue = (u64) StackAllocAlign(&typeStk, td.size, td.align);
        aiacRet ret = ArrayInfoArrayContains(aias, StackAddress_AT, fieldAddressValue + typeAddress, scopeLevel);
        if (!ret.success) continue;
        ArrayInfo* ai = &aias->arr[ret.idx];
        logging("susuc", "Pop array info, S(", ai->pointerAddress, "), scopeLevel: ", ai->scopeLevel, '\n');
        ArrayInfoArrayDelete(aias, ret.idx);
    }
}
void copyArrayInfoFieldToEquivalentField(ArrayInfoArray* aias, u32 typeIdx, u32 addressFirstType, u32 addressCopyType, u32 scopeLevel1, u32 scopeLevel2){
    Symbol* typeSym = &symbolTable[typeIdx];
    Arena typeStk;
    ArenaInit(&typeStk, NULL, stackSize);
    for (u32 i = 0; i < typeSym->u.t.types.count; i++){
        TypeID type = typeSym->u.t.types.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 fieldAddressValue = (u64) StackAllocAlign(&typeStk, td.size, td.align);
        aiacRet ret = ArrayInfoArrayContains(aias, StackAddress_AT, fieldAddressValue + addressFirstType, scopeLevel1);
        if (!ret.success) continue;
        ArrayInfo src = aias->arr[ret.idx];
        logging("susususus", "Copy arrayInfo field to field, from S(", src.pointerAddress, "), scopeLevel: ", scopeLevel1, 
            " to S(", fieldAddressValue + addressCopyType, "), scopeLevel: ", scopeLevel2, ":\n  ");
        addArrayInfo(aias, StackAddress_AT, fieldAddressValue + addressCopyType, scopeLevel2, src.ad, src.nextAccessGoesToExtra);
    }
}
void movPropagation(ArrayInfoArray* aias, Symbol* scope, u32 srcAddress, u8 pointerType, u32 destAddress, u32 scopeLevel){
    ivfctRet ret2 = isVarOfCompostType(scope, srcAddress, pointerType);
    if (ret2.yes){ // Propagating array info field type to field type
        copyArrayInfoFieldToEquivalentField(aias, ret2.typeIdx, srcAddress, destAddress, scopeLevel, scopeLevel);
    } else {
        aiacRet ret = ArrayInfoArrayContains(aias, pointerType, srcAddress, scopeLevel);
        ArrayInfo src = aias->arr[ret.idx];
        if (ret.success){ // Propagating array info var to var
            char pointerTypeC = 'D';
            if (pointerType == StackAddress_AT) pointerTypeC = 'S';
            logging("sccus", "ArrayInfo from ", pointerTypeC, '(', src.pointerAddress, ") to:\n  ");
            addArrayInfo(aias, StackAddress_AT, destAddress, scopeLevel, src.ad, src.nextAccessGoesToExtra);
        }
    }
}
bool isScopeUsingIndexGuarantee(CommandLine* lines, u32 commandCount, u32 indexGuaranteeFIdx, u32 ptrArithmeticFIdx, u32 start, u32 finish){
    for (u32 i = start; i < finish; i++){
        u32 inst = insts[i];
        u32 firstArg = insts[i + 1];
        u32 secondArg = insts[i + 2];
        if (inst == CALL_C && firstArg == ptrArithmeticFIdx){
            if (isThisCallUsingIndexGuarantee(lines, commandCount, i, secondArg + 4, indexGuaranteeFIdx)) 
                continue;
            //todo lin/col of error location
            fprintf(stderr, "Unsafe pointer access without ig(), compile interpretation canceled\n");
            return false;
        }
    }
    return true;
}
bool hasCurrentScopeStkAddressInfo(Symbol* scope, ArrayInfoExMatrix* aies, ArrayData* ad){
    if (ad->setByMovAddS){
        u32 thisScopeIdx = scope - symbolTable;
        for(u32 i = 0; i < symbolTableSize; i++){
            Symbol* s = &symbolTable[i];
            if (s->type != VAR_ID) continue;
            if (s->scopeSymbolIdx != thisScopeIdx) continue;
            if (s->u.v.addressOffset != ad->movAddSValue) continue;
            return true;
        }
    }
    if (ad->extraDataEnabled){
        ArrayInfoExArray *aie = &aies->arr[ad->arrayInfoExtraIdx];
        for (u32 i = 0; i < aie->count; i++){
            if (hasCurrentScopeStkAddressInfo(scope, aies, &aie->arr[i].ad))
                return true;
        }
    }
    return false;
}
void popUsedArrayInfosByFonc(u32Array* expressionEndIdxs, CommandLine* lines, u32 commandCount, u32 instIdx, Symbol* scope, Symbol* fonc, ArrayInfoArray* aia, u32 returnAddress, u32 scopeLevel, bool stackTheNewOnes){
    Arena foncStk;
    ArenaInit(&foncStk, NULL, stackSize);
    for(u32 i = 0; i < fonc->u.f.foncArgs.count; i++){
        TypeID type = fonc->u.f.foncArgs.arr[i].t;
        TypeDimensions td = getTypeDimensions(type);
        u32 argAddress = (u64) StackAllocAlign(&foncStk, td.size, td.align);
        if (i == 0 && fonc->u.f.returns) continue;
        aiacRet ret = ArrayInfoArrayContains(aia, StackAddress_AT, argAddress + returnAddress, scopeLevel);
        if (ret.success){
            if (stackTheNewOnes){
                addArrayInfo(aia, StackAddress_AT, argAddress, scopeLevel + 1, aia->arr[ret.idx].ad, aia->arr[ret.idx].nextAccessGoesToExtra);
            }
            logging("susuc", "Pop array info due to fonc call, S(", argAddress + returnAddress, "), scopeLevel: ", scopeLevel, '\n');
            ArrayInfoArrayDelete(aia, ret.idx);
        }
        if (stackTheNewOnes){
            ivfctRet ret2 = isVarOfCompostTypeForThisArg(expressionEndIdxs, scope, lines, commandCount, instIdx, argAddress + returnAddress);
            if (ret2.yes){
                copyArrayInfoFieldToEquivalentField(aia, ret2.typeIdx, argAddress + returnAddress, argAddress, scopeLevel, scopeLevel + 1);
            }
        }
    }
}
void printArrayInfoExArray(ArrayInfoExMatrix* aiems, ArrayInfoExArray* aies, u32 padding);
void printArrayInfoEx(ArrayInfoExMatrix* aiems, ArrayInfoEx* aie, u32 padding){
    for (u32 i = 0; i < padding; i++)
        putchar(' ');
    printf("offset: %u, arraySize: %u\n", aie->pointerOffset, aie->ad.arraySize);
    if (aie->ad.extraDataEnabled){
        printArrayInfoExArray(aiems, &aiems->arr[aie->ad.arrayInfoExtraIdx], padding + 2);
    }
}
void printArrayInfoExArray(ArrayInfoExMatrix* aiems, ArrayInfoExArray* aies, u32 padding){
    for (u32 i = 0; i < aies->count; i++){
        printArrayInfoEx(aiems, &aies->arr[i], padding);
    }
}
void printArrayInfoArray(ArrayInfoExMatrix* aiems, ArrayInfoArray* aia){
    for (u32 i = 0; i < aia->count; i++){
        ArrayInfo* ai = &aia->arr[i];
        u8 pointerTypeC = 'S';
        if (ai->pointerType == DataAddress_AT) pointerTypeC = 'D';
        printf("ArrayInfo[%u]:\n"
            " address: %c(%u), scopeLevel: %u, arraySize: %u, gte: %s\n", 
            i, pointerTypeC, ai->pointerAddress, ai->scopeLevel, ai->ad.arraySize, boolToCStr(ai->nextAccessGoesToExtra));
        if (ai->ad.extraDataEnabled){
            printArrayInfoExArray(aiems, &aiems->arr[ai->ad.arrayInfoExtraIdx], 2);
        }
    }
}
void addArrayInfoExtra(ArrayInfoExArray* aie, u32 pointerOffset, ArrayData ad){
    ArrayInfoEx new = (ArrayInfoEx){
        .pointerOffset = pointerOffset,
        .ad = ad,
    };
    ArrayInfoExArrayAdd(aie, new);
    char* logmsg = "";
    if (new.ad.extraDataEnabled) logmsg = ", with extra inside";
    logging("sususc", "New arrayInfoExtra, ptrOffset: ", pointerOffset, 
        ", arraySize: ", new.ad.arraySize, logmsg, '\n');
}
// NOTE: unica otimizacao q vai valer a pena GARANTIDO eh rodar o codigo e ja ir botando o resultado; n vale a pena fazer
//  analise em cima de analise a n ser q seja uma q diminua o tempo de execucao de codigo dentro de while qnd rodarmos esses
bool analyseAndPreInterpretIntermediateCode(char* progFile, u32 commandCount, u32 lastCommandIdx){
    logging("s", "Started the analysis and pre interpretation of intermediate code\n");
    //todo o mais certo seria passar esses dados aqui sem ser pelo arquivo e sim por um vetor global que podemos acessar por aqui
    //todo depois da compilação. Pq assim n enche o arquivo com mais dados.
    u32Array expressionEndIdxs;
    u32Array startBlockIdxs;
    u32Array endBlockIdxs;
    loadProgFile(progFile, &startBlockIdxs, &endBlockIdxs, &expressionEndIdxs);
    logging("ssc", "Loaded sucessfully the compiled file: ", progFile, '\n');
    FoncSymbolArray foncSymbols = { 0 };
    FoncSymbolArrayNew(&foncSymbols, 128);
    for(u32 i = 0; i < symbolTableSize; i++){ // Finding all the user-made foncs
        Symbol* s = &symbolTable[i];
        if (s->type == FONC_ID && !s->u.f.primitiveFonc)
            FoncSymbolArrayAdd(&foncSymbols, (FoncSymbol){ .sf = s, .called = false });
    }
    //todo also remove data constants of these codes that we are removing
    removeUnusedIntermediateCode(&foncSymbols, &commandCount, &lastCommandIdx, &startBlockIdxs, &endBlockIdxs, &expressionEndIdxs);
    //* ate aqui eu testei o código e aparentemente ta tudo certo por isso nem vou gastar tanto com logging por aqui no momento
    logging("s", "Removed successfully unused intermediate code\n");
    logging("s", "Started analysing computability of commands\n");
    CommandLine* lines = calloc(commandCount, sizeof(CommandLine));
    // u32 commandsSize = commandCount;
    {
        u32 currentIdx = 0;
        for(u32 i = 0; i < commandCount; i++){ // Create the array of commandLines
            u32 ins = insts[currentIdx];
            lines[i] = (CommandLine){ .cmdHeadIdx = currentIdx, .computable = false };
            currentIdx += commands[ins].argsSize + 1;
        }
    }
    //todo rn in our analysis theres a problem... since global array consts can get uncomp we need to, for correctness,
    //todo check every stack var which correlates to the global array const and if it gets uncomp we need to dirty the
    //todo global array const as well... but again, for what we are going to do this isnt necessary
    //todo see maybeTodo1.fc for understanding this problem
    VariableArray vars = { 0 };
    VariableArrayNew(&vars, 256);
    u32 currentIdx = 0;
    u32 commandIdx = 0;
    //todo sinceramente, depois de escrever sobre esse algoritmo de computabilidade eu tenho CERTEZA que tem alguns casos dos quais eu nao trato aqui
    //todo e q o algoritmo poderia ser melhor, porém, por conta da simplificação de "chegou no uncomp para a execucao aqui" nao é necessario ser tao completo msm
    //todo um caso q eu n trato aqui de incomputabilidade q eh interessante eh o fato de preencher um tipo composto
    //todo com dados menores... rola um MOV q pega de S(endereco1) a S(endereco2) e se tiver algo uncomp no meio ai vc tem q deixar essa estrutura uncomp tb
    addGlobalVars(&vars);
    while(instsQnt != 0 && commandIdx < commandCount){
        analyseFonc(&startBlockIdxs, &endBlockIdxs, &foncSymbols, &vars, lines, &currentIdx, &commandIdx, lastCommandIdx, commandCount);
    }
    // printNonPrimitiveFoncs();
    printInstructions2(&foncSymbols, lines, &startBlockIdxs, &endBlockIdxs, &expressionEndIdxs, commandCount, entryPoint, instsQnt, insts);
    // removeBlkVars(&vars, 0); // isso aqui n precisa rodar -> mas seria assim conceitualmente
    logging("s", "Finished analysing computability of commands\n");

    ArrayInfoArray scopeInfo;
    ArrayInfoArrayNew(&scopeInfo, 1);
    logging("s", "Initializing global arrays info\n");
    for(u32 i = 0; i < symbolTableSize; i++){
        Symbol* s = &symbolTable[i];
        if (s->type != VAR_ID) continue;
        if (!s->u.v.onData) continue;
        if (s->u.v.pointerLevel == 0) continue;
        u32 arraySize = 0;
        for (u32 j = 0; j < arrayVars.count; j++){
            ArrayVar *av = &arrayVars.arr[j];
            if (s == av->varSymbol){
                arraySize = av->arraySize;
                break;
            }
        }
        ArrayInfoArrayAdd(&scopeInfo, (ArrayInfo){
            .scopeLevel = 0,
            .pointerType = DataAddress_AT,
            .pointerAddress = s->u.v.addressOffset,
            .ad = {
                .arraySize = arraySize,
            },
        });
        ArrayInfo gaAdded = scopeInfo.arr[scopeInfo.count - 1];
        logging("s", "New global array info:\n");
        logging("susuc", "Address: D(", gaAdded.pointerAddress, "), arraySize: ", gaAdded.ad.arraySize, '\n');
    }

    //! Special functionality for ArenaAllocAlignBegin !!!
    Symbol* arenaAABeginSymbol = hashStrG("ArenaAllocAlignBegin");
    bool arenaAllocAlignBeginEnabled = (arenaAABeginSymbol->name != NULL);
    u32 arenaAllocAlignBeginArraySize = 0;

    u32 ptrArithmeticFIdx = 0;
    u32 indexGuaranteeFIdx = 0;
    u32 ptrIncrementFIdx = 0;
    for(u32 i = 0; i < sizeof(fArr)/sizeof(fArr[0]); i++){
        if (strcmp(fArr[i].foncName, "pointerArithmetic") == 0){
            ptrArithmeticFIdx = i;
        }
        if (strcmp(fArr[i].foncName, "ig") == 0){
            indexGuaranteeFIdx = i;
        }
        if (strcmp(fArr[i].foncName, "pointerIncrement_") == 0){
            ptrIncrementFIdx = i;
        }
    }
    //todo com main vazia o programa ta crashando em algum lugar aqui
    //todo se vc roda isso aqui num programa sem main ele simplesmente falha
    u32 cmdIdx = instIdxToCommandIdx(lines, commandCount, entryPoint);
    while (cmdIdx < commandCount && lines[cmdIdx].computable){
        cmdIdx++;
    }
    u32 newEntryPoint = 0;
    if (cmdIdx >= commandCount)
        newEntryPoint = lines[cmdIdx - 1].cmdHeadIdx + 
            commands[insts[lines[cmdIdx - 1].cmdHeadIdx]].argsSize + 1; 
    else newEntryPoint = lines[cmdIdx].cmdHeadIdx;

    // We could free this struct down there but man... the program will be finished by then...
    // I dont even know why am I freeing stuff there as well XD.
    ArrayInfoExMatrix exs;
    ArrayInfoExMatrixNew(&exs, 128);

    logging("susuc", "Started assisted interpretation, lineStart: ", 
        instIdxToCommandIdx(lines, commandCount, entryPoint), ", Entry Point: ", entryPoint, '\n');
    Symbol* mainSymbol = hashStrG("main");
    Symbol* scope = mainSymbol;
    u32 scopeLevel = 0;
    for(currentInst = entryPoint; currentInst < newEntryPoint;){
        u32 instIdx = currentInst;
        u32 inst = insts[currentInst];
        #define instsQntCheck(idx) ((idx < instsQnt) ? (insts[idx]) : 0)
        u32 firstArg = instsQntCheck(currentInst + 1);
        u32 secondArg = instsQntCheck(currentInst + 2);
        u32 thirdArg = instsQntCheck(currentInst + 3);

        interpretInst(inst);
        currentInst++;
        if (programErrorFlag){ // for 'exitProgram() called' cases
            return -1;
        }

        if ((inst == MOVSD_C || inst == MOVSS_C)){
            u8 pointerType = StackAddress_AT;
            if (inst == MOVSD_C) pointerType = DataAddress_AT;
            if (scope->u.f.returns && firstArg == 0 && pointerType == StackAddress_AT){ // Setting fonc return with MovSS
                for(u32 i = 0; i < thirdArg; i++){
                    u32 srcAddress = secondArg + i;
                    aiacRet ret = ArrayInfoArrayContains(&scopeInfo, pointerType, srcAddress, scopeLevel);
                    ArrayInfo* ai = &scopeInfo.arr[ret.idx];
                    if (hasCurrentScopeStkAddressInfo(scope, &exs, &ai->ad)){
                        fprintf(stderr, "Returning invalid pointer\n");
                        return -1;
                    }
                }
            }
            // This is a equivalent slower version of simulating the typeStk (but here we need to do this due to lack of info)
            for(u32 i = 0; i < thirdArg; i++){
                u32 srcAddress = secondArg + i;
                u32 destAddress = firstArg + i;
                movPropagation(&scopeInfo, scope, srcAddress, pointerType, destAddress, scopeLevel);
                // The cases where this runs when i > 0 are when we are filling a value with a struct filled with parts
                // therefore this demands popping array info since its copying stuff into stack before copying the whole thing
                // to the aforementioned struct place
                if (i > 0){
                    //* There's still an untreated case... there can be an array info when i == 0 and it is a struct filled with parts but here it doesnt get popped...
                    aiacRet ret = ArrayInfoArrayContains(&scopeInfo, pointerType, srcAddress, scopeLevel);
                    if (ret.success){
                        ArrayInfo* ai = &scopeInfo.arr[ret.idx];
                        logging("susuc", "Pop array info due to struct part filling, S(", ai->pointerAddress, "), scopeLevel: ", ai->scopeLevel, '\n');
                        ArrayInfoArrayDelete(&scopeInfo, ret.idx);
                    }
                }
            }
        }
        if (inst == CALL_C && firstArg == ptrArithmeticFIdx){
            ArrayData* ad = getArrayDataForThisArg(&exs, &scopeInfo, lines, commandCount, instIdx, secondArg + 4, scopeLevel);
            if (!ad) {
                logging("s", "Couldnt find the array data\n");
                return -1;
            }
            u32 index = *((u32*)&memory[secondArg + 8 + stkFrame]);
            logging("susuc", "Array access info, aiSize: ", ad->arraySize, ", aiIndexValue: ", index, '\n');
            if (index >= ad->arraySize){
                //todo lin/col of error location
                fprintf(stderr, "Invalid pointer access detected, compile interpretation canceled\n");
                return -1;
            }
            ArrayData newData = *ad;
            newData.arraySize -= index;
            addArrayInfo(&scopeInfo, StackAddress_AT, secondArg, scopeLevel, newData, false);
        }
        if (inst == CALL_C && firstArg == ptrIncrementFIdx){
            aiacRet ret = ArrayInfoArrayContains(&scopeInfo, StackAddress_AT, secondArg, scopeLevel);
            sodassert(ret.success);
            ArrayInfo* ai = &scopeInfo.arr[ret.idx];
            if (ai->ad.extraDataEnabled){
                u32 cmdIdx = instIdxToCommandIdx(lines, commandCount, instIdx);
                --cmdIdx; // MovSV
                u32 pointerOffset = insts[lines[cmdIdx].cmdHeadIdx + 2];
                ArrayInfoExArray* aie = &exs.arr[ai->ad.arrayInfoExtraIdx];
                for(u32 i = 0; i < aie->count; i++){
                    ArrayInfoEx* aiee = &aie->arr[i];
                    if (aiee->pointerOffset == pointerOffset){
                        ai->nextAccessGoesToExtra = true;
                        if (i != 0){
                            ArrayInfoEx aux = *aiee;
                            aie->arr[i] = aie->arr[0];
                            aie->arr[0] = aux;
                        }
                        break;
                    }
                }
            }
        }
        if (inst == CALL_C){
            FoncDef fd = fArr[firstArg];
            Symbol* fonc = hashStrG(fd.foncName);
            popUsedArrayInfosByFonc(&expressionEndIdxs, lines, commandCount, instIdx, scope, fonc, &scopeInfo, secondArg, scopeLevel, false);
        }
        if (inst == RET_C){
            if (scope->u.f.returns){
                TypeID retType = scope->u.f.foncArgs.arr[0].t;
                Symbol* rtypeSym = &symbolTable[retType.typeIdx];
                if (retType.pointerLevel == 0 && rtypeSym->u.t.types.arr){
                    sodassert(insts[currentInst] == UPDATESTKF_C);
                    u32 stkfArg = -insts[currentInst + 1];
                    copyArrayInfoFieldToEquivalentField(&scopeInfo, retType.typeIdx, 0, stkfArg, scopeLevel, scopeLevel - 1);
                    removeArrayInfoFieldByField(&scopeInfo, retType.typeIdx, 0, scopeLevel);
                }
            }
            for (u32 i = 0; i < scopeInfo.count; i++){
                ArrayInfo* ai = &scopeInfo.arr[i];
                if (ai->scopeLevel == scopeLevel){
                    if (scope->u.f.returns && ai->pointerAddress == 0 && ai->pointerType == StackAddress_AT){
                        // NOTE: here we are using currentInst instead of instIdx
                        sodassert(insts[currentInst] == UPDATESTKF_C);
                        ArrayData ad = ai->ad;
                        if (arenaAllocAlignBeginEnabled){
                            u32 cmdIdx = instIdxToCommandIdx(lines, commandCount, currentInst);
                            --cmdIdx; // JMPT_C 
                            u32 jmptArg = insts[lines[cmdIdx].cmdHeadIdx + 1];
                            if (jmptArg == arenaAABeginSymbol->u.f.fu.instIdx){
                                ad.arraySize = arenaAllocAlignBeginArraySize;
                            }
                        }
                        // This is for cases when the fonc returns a pointer
                        addArrayInfo(&scopeInfo, StackAddress_AT, -insts[currentInst + 1], scopeLevel - 1, ad, ai->nextAccessGoesToExtra);
                    }
                    logging("susuc", "Pop array info due to RET_C, S(", ai->pointerAddress, "), scopeLevel: ", ai->scopeLevel, '\n');
                    ArrayInfoArrayDelete(&scopeInfo, i);
                    --i; // The last element of the array will be put on top of the one we deleted
                    // thats why we need to go back 1 index value
                }
            }
            bool foundFonc = false;
            for (u32 i = 0; i < foncSymbols.count; i++){
                FoncSymbol* fs = &foncSymbols.arr[i];
                if (currentInst >= fs->sf->u.f.fu.instIdx && currentInst <= fs->sf->u.f.lastRetInstIdx){
                    scope = fs->sf;
                    foundFonc = true;
                }
            }
            if (!foundFonc) scope = mainSymbol;
            strToCStr(scopeCStr, scope->name, scope->nameLen);
            logging("ssc", "Returned back to scope ", scopeCStr, '\n');
            scopeLevel--;
        }
        if (arenaAllocAlignBeginEnabled && inst == JMPT_C && firstArg == arenaAABeginSymbol->u.f.fu.instIdx){
            // 8 == 2 sizeof(pointer)
            u32 byteSizeArg = *((u32*)&memory[stkFrame + 8]);
            u32 typeSizeArg = *((u32*)&memory[stkFrame + 16]);
            arenaAllocAlignBeginArraySize = byteSizeArg / typeSizeArg;
        }
        if (inst == JMPT_C){
            u32 nextIdx = instIdx + commands[JMPT_C].argsSize + 1;
            if (nextIdx < instsQnt && insts[nextIdx] == UPDATESTKF_C){
                u32 jmptArg = insts[instIdx + 1];
                Symbol* fonc = FoncSymbolArrayGetFonc(&foncSymbols, jmptArg)->sf;
                // -insts[nextIdx + 1] because of the negative number in the UPDATESTKF below
                popUsedArrayInfosByFonc(&expressionEndIdxs, lines, commandCount, instIdx, scope, fonc, &scopeInfo, -insts[nextIdx + 1], scopeLevel, true);
                scope = fonc;
                scopeLevel++;
                strToCStr(scopeCStr, scope->name, scope->nameLen);
                logging("sssuc", "Went to scope: ", scopeCStr, ", scopeLevel: ", scopeLevel,'\n');
            }
        }
        if (inst == MOVADDS_C){
            ArrayData newArData = {
                .arraySize = 1,
                .setByMovAddS = true,
                .movAddSValue = secondArg,
            };
            ivfctRet ret2 = isVarOfCompostType(scope, secondArg, StackAddress_AT);
            if (ret2.yes){
                ArrayInfoExArray newAia;
                ArrayInfoExArrayNew(&newAia, 1);
                Symbol* typeSym = &symbolTable[ret2.typeIdx];
                Arena typeStk;
                ArenaInit(&typeStk, NULL, stackSize);
                for (u32 i = 0; i < typeSym->u.t.types.count; i++){
                    TypeID type = typeSym->u.t.types.arr[i].t;
                    TypeDimensions td = getTypeDimensions(type);
                    u32 fieldAddressValue = (u64) StackAllocAlign(&typeStk, td.size, td.align);
                    aiacRet ret = ArrayInfoArrayContains(&scopeInfo, StackAddress_AT, fieldAddressValue + secondArg, scopeLevel);
                    if (ret.success){
                        addArrayInfoExtra(&newAia, fieldAddressValue, scopeInfo.arr[ret.idx].ad);
                    }
                }
                ArrayInfoExMatrixAdd(&exs, newAia);
                newArData.extraDataEnabled = true;
                newArData.arrayInfoExtraIdx = exs.count - 1;
            } else {
                aiacRet ret = ArrayInfoArrayContains(&scopeInfo, StackAddress_AT, secondArg, scopeLevel);
                if (ret.success){
                    ArrayInfoExArray newAia;
                    ArrayInfoExArrayNew(&newAia, 1);
                    addArrayInfoExtra(&newAia, 0, scopeInfo.arr[ret.idx].ad);
                    ArrayInfoExMatrixAdd(&exs, newAia);
                    newArData.extraDataEnabled = true;
                    newArData.arrayInfoExtraIdx = exs.count - 1;
                }
            }
            addArrayInfo(&scopeInfo, StackAddress_AT, firstArg, scopeLevel, newArData, false);
        }
        if (inst == ACCESSINGADDMOVSS_C){
            aiacRet ret = ArrayInfoArrayContains(&scopeInfo, StackAddress_AT, firstArg, scopeLevel);
            sodassert(ret.success);
            ArrayInfoArrayDelete(&scopeInfo, ret.idx);
            logging("susuc", "Pop array info due to ACCESSINGADDMOVSS_C, S(", firstArg, "), scopeLevel: ", scopeLevel, '\n');
        }
        if (inst == MOVACCESSINGADDSS_C){
            aiacRet ret = ArrayInfoArrayContains(&scopeInfo, StackAddress_AT, secondArg, scopeLevel);
            sodassert(ret.success);
            if (scopeInfo.arr[ret.idx].ad.extraDataEnabled){
                addArrayInfo(&scopeInfo, StackAddress_AT, firstArg, scopeLevel, scopeInfo.arr[ret.idx].ad, true);
                if (firstArg != secondArg){
                    ArrayInfoArrayDelete(&scopeInfo, ret.idx);
                    logging("susuc", "Pop array info due to MOVACCESSINGADDSS_C, S(", secondArg, "), scopeLevel: ", scopeLevel, '\n');
                }
            } else {
                ArrayInfoArrayDelete(&scopeInfo, ret.idx);
                logging("susuc", "Pop array info due to MOVACCESSINGADDSS_C, S(", secondArg, "), scopeLevel: ", scopeLevel, '\n');
            }
        }
        // stkFrame actually won't need to be saved because we are going to stop only in main() procedure...
    }
    entryPoint = newEntryPoint;

    printArrayInfoArray(&exs, &scopeInfo);

    for(u32 i = 0; i < foncSymbols.count; i++){
        FoncSymbol* fs = &foncSymbols.arr[i];
        fs->called = false;
    }
    { // Foncs called in the uncomp code part
        u32 currentIdx = entryPoint;
        while(currentIdx <= lastCommandIdx){
            u32 ins = insts[currentIdx];
            if(ins == JMPT_C){
                u32 nextIdx = currentIdx + commands[JMPT_C].argsSize + 1;
                if(nextIdx < instsQnt && insts[nextIdx] == UPDATESTKF_C){
                    u32 jmptArg = insts[currentIdx + 1];
                    doesThisFoncCallAnotherFonc(&foncSymbols, jmptArg); // Marking all called foncs
                }
            }
            currentIdx += commands[ins].argsSize + 1;
        }
    }

    for (u32 i = 0; i < foncSymbols.count; i++){
        FoncSymbol *fs = &foncSymbols.arr[i];
        if (fs->called){
            if (!isScopeUsingIndexGuarantee(lines, commandCount, indexGuaranteeFIdx, ptrArithmeticFIdx, fs->sf->u.f.fu.instIdx, fs->sf->u.f.lastRetInstIdx))
                return -1;
        }
    }
    if (!isScopeUsingIndexGuarantee(lines, commandCount, indexGuaranteeFIdx, ptrArithmeticFIdx, newEntryPoint, instsQnt))
        return -1;

    //todo temos esse caso com overwriting indevido e devido:
    // new(u8* aIp &charBuffer.arr[7])
    // set(u8* aIp &aIp[1])
    // setando o aIp com novo valor é um overwrite devido porém qnd vc tem um MOVSS
    // com arrayInfo na direita e esquerda o valor da direita deve ser eliminado
    // mas acaba nao sendo. Se eu coloco '&aIp[1]' numa variavel anterior mesmo assim da o
    // mesmo problema 
    logging("suc", "Finished assisted interpretation, new Entry Point: ", entryPoint, '\n');
    saveProgFile(progFile, memory, dataSize, NULL, 0, &memory[dataSize], stkSize, 
        entryPoint, instsQnt, insts, NULL, NULL, NULL);
    free(vars.arr);
    free(lines);
    free(foncSymbols.arr);
    free(memory);
    free(scopeInfo.arr);
    return 0;
}
// In this project I use a lot of similar words interchangeably like: var/address, 
// blockLevel/scopeLevel, fonc/scope, so sometimes things feel like the same when they arent,
// my bad :(