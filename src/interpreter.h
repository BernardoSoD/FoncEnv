#ifndef INTERPRETER_H
#define INTERPRETER_H
#include "sodUtils.h"
#include "arena.h"
#include <stdio.h>
enum Command{ UPDATESTKF_C, MOVSS_C, MOVSD_C, MOVSV_C, JMPT_C, JMPS_C, JMP2S_C, RET_C, CALL_C, MOVADDS_C, MOVACCESSINGADDSS_C, 
    ACCESSINGADDMOVSS_C, DONOTHING_C, COMMAND_COUNT_C};
#define foncsSize (512)
#define stackSize (32768)
#define initialMemorySize (1024)
enum ArgType{ StackAddress_AT, DataAddress_AT, Value_AT, NotUsed_AT };
typedef struct Program{
    Arena data;
    u32 instEntryPoint;
    u32 commandCount;
    u32 lastCommandIdx;
    u32Array instructions;
    u32Array startBlockIdxs;
    u32Array endBlockIdxs;
    u32Array expressionEndIdxs;
    bool foundMain;
    u8 compileDebugInfoFlag;
    FILE* dumpFile;
}Program;
typedef u32 add;
typedef struct arr{
    add array;
    u32 count, size;
}arr, u64ArrayFonc, StrArrayFonc;
void initInterpretStuffAndSymbols(bool foncsAlreadyDefined);
void analyseAndPreInterpretIntermediateCode(char* progFile, u32 commandCount, u32 lastCommandIdx);
void saveProgFile(char* progFile, void* dataBuf, u32 dataSize, void* data2Buf, u32 data2Size, void* stackBuf, u32 stkSize, 
        u32 entryPoint, u32 instsCount, u32* instsBuf, u32Array* startBlockIdxs, u32Array* endBlockIdxs, u32Array* expressionEndIdxs);
void interpret(char* progFile);
void printInstructions(u32 entryPoint, u32 instCount, u32* insts);
// Essas estruturas serao uteis na hr de passar o codigo pra C
#define boolFoncA(foncSubName, type1) \
    typedef struct type1##foncSubName##STRUCT{ u8 r; type1 i1, i2; }type1##foncSubName##STRUCT;
#define opFoncA(foncSubName, type1) \
    typedef struct type1##foncSubName##STRUCT{ type1 r, i1, i2; }type1##foncSubName##STRUCT;
#define opFonc2A(foncSubName, type1) \
    typedef struct type1##foncSubName##STRUCT{ type1 r, i1; }type1##foncSubName##STRUCT;
#define opFonc3A(foncSubName, type1) \
    typedef struct type1##foncSubName##STRUCT{ type1 r, i1; u8 i2; }type1##foncSubName##STRUCT;
#define foncsT1A(type) \
boolFoncA(eq, type) \
boolFoncA(neq, type) \
boolFoncA(gr, type) \
boolFoncA(geq, type) \
boolFoncA(ls, type) \
boolFoncA(leq, type) \
opFoncA(add, type) \
opFoncA(sub, type) \
opFoncA(mul, type) \
opFoncA(div, type)
#define foncsT2A(type) \
foncsT1A(type) \
opFoncA(mod, type)
foncsT2A(i32)
foncsT2A(i64)
foncsT2A(u8)
foncsT2A(u32)
foncsT2A(u64)
foncsT1A(f32)
typedef struct f32modSTRUCT{ f32 r, i1, i2; }f32modSTRUCT;
foncsT1A(f64)
typedef struct f64modSTRUCT{ f64 r, i1, i2; }f64modSTRUCT;
opFoncA(and, u8)
opFoncA(or, u8)
opFonc2A(not, u8)
opFoncA(bitand, u8)
opFoncA(bitand, u32)
opFoncA(bitand, u64)
opFoncA(bitor, u8)
opFoncA(bitor, u32)
opFoncA(bitor, u64)
opFoncA(bitxor, u8)
opFoncA(bitxor, u32)
opFoncA(bitxor, u64)
opFonc2A(bitnot, u8)
opFonc2A(bitnot, u32)
opFonc2A(bitnot, u64)
opFonc3A(lshift, u8)
opFonc3A(lshift, u32)
opFonc3A(lshift, u64)
opFonc3A(rshift, u8)
opFonc3A(rshift, u32)
opFonc3A(rshift, u64)
typedef struct exitProgramSTRUCT{}exitProgramSTRUCT;
typedef struct printInternSTRUCT{ add str; u32 count; }printInternSTRUCT;
typedef struct c8ConcatInternSTRUCT{ add str; add countAdd; add sizeAdd; u8 c; }c8ConcatInternSTRUCT;
typedef struct bConcatInternSTRUCT{ add str; add countAdd; add sizeAdd; u8 b; }bConcatInternSTRUCT;
#define concatFoncA(type) \
    typedef struct type##ConcatInternSTRUCT{ add str; add countAdd; add sizeAdd; type elem; }type##ConcatInternSTRUCT;
concatFoncA(u8)
concatFoncA(i32)
concatFoncA(u32)
concatFoncA(f32)
concatFoncA(i64)
concatFoncA(u64)
concatFoncA(f64)
concatFoncA(add)
typedef struct f32ConcatPreciseInternSTRUCT{ add str; add countAdd; add sizeAdd; f32 elem; u8 decimalDigits; }f32ConcatPreciseInternSTRUCT;
typedef struct f64ConcatPreciseInternSTRUCT{ add str; add countAdd; add sizeAdd; f64 elem; u8 decimalDigits; }f64ConcatPreciseInternSTRUCT;
#define castFoncA(type1, type2) \
    typedef struct type1##to##type2##STRUCT{ type2 r; type1 c; }type1##to##type2##STRUCT;
#define castFoncT1A(type1) \
castFoncA(type1, u8) \
castFoncA(type1, i32) \
castFoncA(type1, u32) \
castFoncA(type1, f32) \
castFoncA(type1, i64) \
castFoncA(type1, u64) \
castFoncA(type1, f64)
castFoncT1A(u8)
castFoncT1A(i32)
castFoncT1A(u32)
castFoncT1A(f32)
castFoncT1A(i64)
castFoncT1A(u64)
castFoncT1A(f64)
typedef struct addtou32STRUCT{ u32 r; add c; }addtou32STRUCT;
typedef struct pointerArithmeticSTRUCT{ add ret; add ptr; u32 idx; u32 dataSize; }pointerArithmeticSTRUCT;
typedef struct pointerIncrementSTRUCT{ add ret; u32 incr; }pointerIncrementSTRUCT;
typedef struct asserteSTRUCT{ u8 condition; add strAdd; }asserteSTRUCT;
typedef struct WindowInitSTRUCT{ u64 window; add cStrWindowName; i32 screenWidth; i32 screenHeight; }WindowInitSTRUCT;
typedef struct randSetSeedSTRUCT{ u32 seed; }randSetSeedSTRUCT;
typedef struct randPercentageSTRUCT{ f32 ret; }randPercentageSTRUCT;
typedef struct randNumberSTRUCT{ i32 ret; i32 min; i32 max; }randNumberSTRUCT;
typedef struct GLUniform1iSTRUCT{ i32 uniformLocation; i32 arg; }GLUniform1iSTRUCT;
typedef struct GLUniform4fSTRUCT{ i32 uniformLocation; f32 arg0; f32 arg1; f32 arg2; f32 arg3; }GLUniform4fSTRUCT;
typedef struct getTimeSTRUCT{ u64 ret; }getTimeSTRUCT, SDLGetTicksSTRUCT;
typedef struct atanFSTRUCT{ f32 ret; f32 arg; }atanFSTRUCT;
typedef struct sqrtFSTRUCT{ f32 ret; f32 arg; }sqrtFSTRUCT;
typedef struct fileOpenSTRUCT{ u64 fileID; add cStrFileName; add cStrFileAccessMode; }fileOpenSTRUCT;
typedef struct fileSeekSTRUCT{ u64 fileID; u32 offset; u8 seekOption; }fileSeekSTRUCT;
typedef struct fileTellSTRUCT{ u32 retSize; u64 fileID; }fileTellSTRUCT;
typedef struct fileCloseSTRUCT{ u64 fileID; }fileCloseSTRUCT;
typedef struct fileReadSTRUCT{ u64 fileID; u32 bytesCount; add outBuffer; }fileReadSTRUCT, fileWriteSTRUCT;
typedef struct f32floorSTRUCT{ f32 ret; f32 arg; }f32floorSTRUCT;
typedef struct sinFSTRUCT{ f32 ret; f32 rad; }sinFSTRUCT;
typedef struct cosFSTRUCT{ f32 ret; f32 rad; }cosFSTRUCT;
typedef struct absdSTRUCT{ i32 ret; i32 arg; }absdSTRUCT;
typedef struct absldSTRUCT{ i64 ret; i64 arg; }absldSTRUCT;
typedef struct absfSTRUCT{ f32 ret; f32 arg; }absfSTRUCT;
typedef struct abslfSTRUCT{ f64 ret; f64 arg; }abslfSTRUCT;
typedef struct isAlphaSTRUCT{ u8 ret; u8 character; }isAlphaSTRUCT, isSpaceSTRUCT, isDigitSTRUCT, isLowerSTRUCT, isUpperSTRUCT, isPunctSTRUCT, isControlSTRUCT;
typedef struct memcpybSTRUCT{ add destAdd; add origAdd; u32 size; }memcpybSTRUCT;
typedef struct memsetbSTRUCT{ add destAdd; u8 byte; u32 size; }memsetbSTRUCT;
typedef struct memmovebSTRUCT{ add destAdd; add origAdd; u32 size; }memmovebSTRUCT;
typedef struct strtou32STRUCT{ u32 ret; add str; add out_add; u8 base; }strtou32STRUCT;
typedef struct getSymbolIDSTRUCT{ u64 symbolID; add strSymbolName; u32 strSymbolLength; add scopeStr; u32 scopeLen; }getSymbolIDSTRUCT;
typedef struct SDLSwapWindowSTRUCT{ u64 window; }SDLSwapWindowSTRUCT;
typedef struct GLClearSTRUCT{ u8 r; u8 g; u8 b; u8 a; }GLClearSTRUCT;
typedef struct GLBindBufferSTRUCT{ u32 bufferEnum; u32 bufferID; }GLBindBufferSTRUCT;
typedef struct GLBufferSubDataSTRUCT{ u32 bufferEnum; i64 offset; u64 size; add data; }GLBufferSubDataSTRUCT;
typedef struct GLDrawArraysSTRUCT{ u32 primitiveEnum; i32 first; u32 count; }GLDrawArraysSTRUCT;
typedef struct GLBindTextureSTRUCT{ u32 textureType; u32 texture; }GLBindTextureSTRUCT;
typedef struct GLGenTexturesSTRUCT{ u32 count; add u32Add; }GLGenTexturesSTRUCT;
typedef struct GLTexParameteriSTRUCT{ u32 textureType; u32 parameterEnum; i32 opt; }GLTexParameteriSTRUCT;
typedef struct GLTexImage2DSTRUCT{ u32 textureType; i32 lod; i32 internalFormat; u32 textureWidth; u32 textureHeight; i32 pixelDataFormat; i32 pixelDataType; add data; }GLTexImage2DSTRUCT;
typedef struct GLTexImage2D2STRUCT{ u32 textureType; i32 lod; i32 internalFormat; u32 textureWidth; u32 textureHeight; i32 pixelDataFormat; i32 pixelDataType; u64 data; }GLTexImage2D2STRUCT;
typedef struct GLCheckErrorSTRUCT{ add charBufferAdd; u32 charBufferSize; u32 objectID; i32 ivType; u8 isShader; }GLCheckErrorSTRUCT;
typedef struct GLCreateShaderSTRUCT{ u32 shaderID; u32 shaderType; }GLCreateShaderSTRUCT;
typedef struct GLShaderSourceSTRUCT{ u32 shaderID; add cStrShaderSource; }GLShaderSourceSTRUCT;
typedef struct GLCompileShaderSTRUCT{ u32 shaderID; }GLCompileShaderSTRUCT;
typedef struct GLGetUniformLocationSTRUCT{ i32 loc; u32 shaderProgram; add cStrUniformName; }GLGetUniformLocationSTRUCT;
typedef struct GLGenerateMipmapSTRUCT{ u32 textureType; }GLGenerateMipmapSTRUCT;
typedef struct FTLibInitSTRUCT{ add u64AddFTLib; }FTLibInitSTRUCT;
typedef struct FTLibFreeSTRUCT{ u64 ftlib; }FTLibFreeSTRUCT;
typedef struct FTFaceInitSTRUCT{ u64 ftlib; add u64AddFTFace; add cStrFontAdd; }FTFaceInitSTRUCT;
typedef struct FTFaceFreeSTRUCT{ u64 face; }FTFaceFreeSTRUCT;
typedef struct FTFaceSetPixelSizeSTRUCT{ u64 face; u32 fontHeight; }FTFaceSetPixelSizeSTRUCT;
typedef struct FTFaceLoadCharSTRUCT{ u64 face; u32 character; }FTFaceLoadCharSTRUCT;
typedef struct FTFaceGetCharacterInfoSTRUCT{ u64 face; add i32AddSizeX; add i32AddSizeY; add i32AddBearingX; add i32AddBearingY; add i32AddAdvance; }FTFaceGetCharacterInfoSTRUCT;
typedef struct FTFaceGetByteSTRUCT{ u8 byte; u64 face; u32 idx; }FTFaceGetByteSTRUCT;
typedef struct STBImageLoadSTRUCT{ u64 dataPointer; add cStrImagePath; add i32AddWidth; add i32AddHeight; add i32AddNrChannels; }STBImageLoadSTRUCT;
typedef struct STBImageFreeSTRUCT{ u64 dataPointer; }STBImageFreeSTRUCT;
typedef struct STBImageFlipVerticallyOnLoadSTRUCT{ u8 flag; }STBImageFlipVerticallyOnLoadSTRUCT;
typedef struct GLCreateProgramSTRUCT{ u32 programRet; }GLCreateProgramSTRUCT;
typedef struct GLAttachShaderSTRUCT{ u32 program; u32 shader; }GLAttachShaderSTRUCT;
typedef struct GLLinkProgramSTRUCT{ u32 program; }GLLinkProgramSTRUCT, GLValidateProgramSTRUCT;
typedef struct GLDeleteShaderSTRUCT{ u32 shader; }GLDeleteShaderSTRUCT;
typedef struct GLGenVertexArraysSTRUCT{ u32 count; add u32AddVao; }GLGenVertexArraysSTRUCT;
typedef struct GLBindVertexArraySTRUCT{ u32 vao; }GLBindVertexArraySTRUCT;
typedef struct GLGenBuffersSTRUCT{ u32 count; add u32AddVbo; }GLGenBuffersSTRUCT;
typedef struct GLBufferDataSTRUCT{ u32 bufTarget; u32 size; add initialData; u32 usageEnum; }GLBufferDataSTRUCT;
typedef struct GLVertexAttribPointerSTRUCT{ u32 vAttribIdx; u32 nComponents; u32 compType; u8 normalized; u32 stride; u32 offset; }GLVertexAttribPointerSTRUCT;
typedef struct GLEnableVertexAttribArraySTRUCT{ u32 vAttribIdx; }GLEnableVertexAttribArraySTRUCT;
typedef struct GLEnableSTRUCT{ u32 GLCapabilityEnum; }GLEnableSTRUCT;
typedef struct GLBlendFuncSTRUCT{ u32 sFactor; u32 dFactor; }GLBlendFuncSTRUCT;
typedef struct GLUseProgramSTRUCT{ u32 program; }GLUseProgramSTRUCT;
typedef struct checkGeneralErrorSTRUCT{}checkGeneralErrorSTRUCT;
typedef struct SDLGetEventSizeSTRUCT{ u32 sdlEventSizeRet; }SDLGetEventSizeSTRUCT;
typedef struct SDLGetEventAlignSTRUCT{ u32 sdlEventAlignRet; }SDLGetEventAlignSTRUCT;
typedef struct SDLGetWindowFlagsSTRUCT{ u32 flagsRet; u64 window; }SDLGetWindowFlagsSTRUCT;
typedef struct GLMGetMat4SizeSTRUCT{ u32 sizeRet; }GLMGetMat4SizeSTRUCT;
typedef struct GLMGetMat4AlignSTRUCT{ u32 alignRet; }GLMGetMat4AlignSTRUCT;
typedef struct GLMPerspectiveSTRUCT{ f32 fovy; f32 aspect; f32 nearZ; f32 farZ; add mat4Add; }GLMPerspectiveSTRUCT;
typedef struct GLMOrthograficSTRUCT{ f32 left; f32 right; f32 btm; f32 top; f32 nearZ; f32 farZ; add mat4Add; }GLMOrthograficSTRUCT;
//! We using addresses here so that we dont need to keep "V3" struct inside the SymbolTable
typedef struct GLMLookAtSTRUCT{ add vec3AddEye; add vec3AddCenter; add vec3AddUp; add mat4Add; }GLMLookAtSTRUCT;
typedef struct GLMMat4MulSTRUCT{ add mat4AddDest; add mat4Add1; add mat4Add2; }GLMMat4MulSTRUCT;
typedef struct GLUniformMatrix4fvSTRUCT{ i32 uniformLocation; u32 count; add mat4Add; u8 transpose; }GLUniformMatrix4fvSTRUCT;
typedef struct SDLEventPollSTRUCT{ u8 boolRet; add sdlEventAdd; }SDLEventPollSTRUCT;
typedef struct SDLEventGetMouseButtonIndexSTRUCT{ u32 buttonRet; add sdlEventAdd; }SDLEventGetMouseButtonIndexSTRUCT;
typedef struct SDLEventGetPhysicalKeyCodeSTRUCT{ u32 keyRet; add sdlEventAdd; }SDLEventGetPhysicalKeyCodeSTRUCT;
typedef struct SDLEventGetTypeSTRUCT{ u32 eventTypeRet; add sdlEventAdd; }SDLEventGetTypeSTRUCT;
typedef struct SDLEventKeyboardKeyRepeatSTRUCT{ u8 boolRet; add sdlEventAdd; }SDLEventKeyboardKeyRepeatSTRUCT;
typedef struct SDLEventMouseGetRelativeXMotionSTRUCT{ i32 ret; add sdlEventAdd; }SDLEventMouseGetRelativeXMotionSTRUCT;
typedef struct SDLEventMouseGetRelativeYMotionSTRUCT{ i32 ret; add sdlEventAdd; }SDLEventMouseGetRelativeYMotionSTRUCT;
typedef struct SDLEventMouseGetRelativeXSTRUCT{ i32 ret; add sdlEventAdd; }SDLEventMouseGetRelativeXSTRUCT;
typedef struct SDLEventMouseGetRelativeYSTRUCT{ i32 ret; add sdlEventAdd; }SDLEventMouseGetRelativeYSTRUCT;
typedef struct SDLEventMouseWheelGetInstanceSTRUCT{ u32 ret; add sdlEventAdd; }SDLEventMouseWheelGetInstanceSTRUCT;
typedef struct SDLEventMouseWheelGetDirectionSTRUCT{ u32 ret; add sdlEventAdd; }SDLEventMouseWheelGetDirectionSTRUCT;
typedef struct SDLEventMouseWheelGetXSTRUCT{ i32 ret; add sdlEventAdd; }SDLEventMouseWheelGetXSTRUCT;
typedef struct SDLEventMouseWheelGetYSTRUCT{ i32 ret; add sdlEventAdd; }SDLEventMouseWheelGetYSTRUCT;
typedef struct SDLEventWindowIDSTRUCT{ u8 ret; add sdlEventAdd; }SDLEventWindowIDSTRUCT;
typedef struct SDLDelaySTRUCT{ u32 ms; }SDLDelaySTRUCT;
typedef struct Mat4SetIdentitySTRUCT{ add mat4Add; }Mat4SetIdentitySTRUCT;
typedef struct GLMTranslateSTRUCT{ add mat4Add; f32 x; f32 y; f32 z; }GLMTranslateSTRUCT;
typedef struct GLMRotateSTRUCT{ add mat4Add; f32 angle; f32 xAxis; f32 yAxis; f32 zAxis; }GLMRotateSTRUCT;
typedef struct GLMScaleSTRUCT{ add mat4Add; f32 xScale; f32 yScale; f32 zScale; }GLMScaleSTRUCT;
//! Infelizmente nesse aki precisaremos de um endereço de um V3 alem do mat4 :/
typedef struct GLMMat4Mulv3STRUCT{ add mat4Add; f32 xV; f32 yV; f32 zV; f32 last; add vec3Add; }GLMMat4Mulv3STRUCT;
typedef struct SymbolGetTypeSTRUCT{ u8 symbolType; u64 symbolID; }SymbolGetTypeSTRUCT;
typedef struct SymbolGetNameLenSTRUCT{ u32 nameLen; u64 symbolID; }SymbolGetNameLenSTRUCT;
typedef struct SymbolGetNameSTRUCT{ add cStrAdd; u64 symbolID; }SymbolGetNameSTRUCT;
typedef struct SymbolGetInfoTextLenSTRUCT{ u32 infoLen; u64 symbolID; }SymbolGetInfoTextLenSTRUCT;
typedef struct SymbolGetInfoTextSTRUCT{ add infoText; u64 symbolID; }SymbolGetInfoTextSTRUCT;
typedef struct getCWDSTRUCT{ u32 strSize; add c8Add; u32 bufSize; }getCWDSTRUCT;
typedef struct GLPixelStoreiSTRUCT{ u32 pname; i32 param; }GLPixelStoreiSTRUCT;
//todo remove struct below
typedef struct symbolTableShiftAndSTRUCT{ add patternStr; u32 patternLen; add scopeStr; u32 scopeLen; add u64ArrAdd; }symbolTableShiftAndSTRUCT;
//todo remove struct below
typedef struct typeShiftAndSTRUCT{ add symbolInfoAdd; add patternStr; u32 patternLen; add strArrAdd; add charArrAdd; }typeShiftAndSTRUCT;
//todo remove struct below
typedef struct foncCompileSTRUCT{ add cStrFileName; add cStrOutputFileName; u8 compileDebugInfoFlag; add parsePoints; add charBufferArr; }foncCompileSTRUCT;
#endif