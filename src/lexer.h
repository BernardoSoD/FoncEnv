#ifndef LEXER_H
#define LEXER_H
#include "sodUtils.h"
#include "interpreter.h"
#include <stdbool.h>
typedef struct Token{
	u32 id; // Token ID, which is unicode code point for a single-char token, < 0 for a multichar, eof or error
	union{
		struct {
			// The string for T_Str or T_Id (not 0-terminated, because it comes from the fileBuffer, thats why we need the len)
			c8 *str;
			// This is the length of the characters NOT THE STRING. The string can have
			// escape characters like '\t' which has size of 2 bytes but in the len will
			// be accounted for just 1. SO BE CAREFUL when you actually need to know the
			// length of the string
			u32 len;
		} s;
		f64 flt; // double constant value for T_Flt
		i64 inte; // long long int constant value for T_Int or T_Char
	} u;
}Token;
typedef enum TokenType{ T_EOF = 256, T_Error, T_Int, T_Flt, T_Char, T_Id, T_Fonc, T_Pointer, T_Str, T_Comment, T_Type, T_Unused }TokenType;
typedef struct ParsePointInfo{
	add parsePoint;
	u32 parseType;
}ParsePointInfo;
typedef struct ParsePointInfoArray{
	add parsePoints;
	u32 count, size;
}ParsePointInfoArray;
typedef struct Lexer{
	c8 *fileName, *fileBuffer, *eof, *parsePoint;
	// Printf buffer
	c8Array outStr;
	// Lexer parse locations for error messages
	c8 *firstCharLoc, *lastCharLoc;
	Token lastTkn;
	// Used when called inside FonC
	ParsePointInfoArray* parsePoints;
	// Used when called inside FonC
	arr* errorCharBuffer;
	bool abortCompilation;
}Lexer;
void LexerInit(Lexer* l, c8* fileName, c8* fileBuffer, u64 fileSize, ParsePointInfoArray* parsePoints, arr* errorCharBuffer);
void TokenGetNext(Lexer *lexer);
// This is not supposed to be used with GetNext (or its one or the other, because they change the same "lastTkn")
// If you reach a point where you need both you may consider creating a new token basically (which is the sum of previously two individual tokens)
void TokenPeek(Lexer* l);
// Stacks the token string in a buffer for printing
void TokenStackInPrint(Lexer *lexer);
// Prints the token buffer
void TokenBufferPrint(Lexer* lex);
// Triggers a parse error
void ParseErrorTrigger(Lexer* l, char* msg);
// Triggers a parse warning
void ParseWarningTrigger(Lexer* l, char* msg);
i32 parseChar(c8 *p, c8 **q);
#endif