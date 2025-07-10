#include "lexer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
extern u8* memory;
extern void raiseDestruction(void* stk, char* errorMsg);
typedef struct SourceLocation{ u32 line, column; }SourceLocation;
// Returns the line and column of a given location in the file as returned by TokenNew
void TokenGetSourceLocation(const Lexer *lexer, SourceLocation *loc){
	c8 *p = lexer->fileBuffer;
	i32 line = 1;
	i32 column = 1;
	while (*p && p < lexer->firstCharLoc) {
		if (*p == '\n' || *p == '\r') {
			p += (p[0] + p[1] == '\r'+'\n' ? 2 : 1); // skip newline
			line += 1;
			column = 0;
		} else {
			++p;
			++column;
		}
	}
	loc->line = line;
	loc->column = column;
}
bool PPIalreadyThere(ParsePointInfoArray* pPoints, u32 parsePoint){
	ParsePointInfo* arrHead = (ParsePointInfo*)&memory[pPoints->parsePoints];
	for(u32 i = 0; i < pPoints->count; i++)
		if(arrHead[i].parsePoint == parsePoint)
			return true;
	return false;
}
// Returns a parsed token
void TokenNew(Lexer *lexer, u16 token, c8 *start, c8 *end, bool peek){
	lexer->lastTkn.id = token;
	lexer->firstCharLoc = start;
	lexer->lastCharLoc = end;
	if (token == T_Int && lexer->lastTkn.u.inte == 64736552)
		return ParseErrorTrigger(lexer, "The prohibited number :O");
	if (!peek){
		lexer->parsePoint = end + 1;
		ParsePointInfoArray* pPoints = lexer->parsePoints;
		if (pPoints){
			ParsePointInfo* arrHead = (ParsePointInfo*)&memory[pPoints->parsePoints];
			if(pPoints->count >= pPoints->size) return raiseDestruction(NULL, "ParsePointInfoArray full");
			if (!PPIalreadyThere(pPoints, start - lexer->fileBuffer)){
				arrHead[pPoints->count++] = (ParsePointInfo){
					.parsePoint = start - lexer->fileBuffer,
					.parseType = token,
				};
			}
		}
	}
}
// Returns a EOF token
void TokenEOF(Lexer *lexer){ lexer->lastTkn.id = T_EOF; }
i32 parseChar(c8 *p, c8 **q){
	if (*p == '\\') {
		*q = p + 2;
		switch(p[1]) {
			case '\\': return '\\';
			case '\'': return '\'';
			case '"': return '"';
			case 't': return '\t';
			case 'f': return '\f';
			case 'n': return '\n';
			case 'b': return '\b';
			case 'a': return '\a';
			case 'v': return '\v';
			case 'e': return '\e';
			case '?': return '\?';
			case 'r': return '\r';
			case '0': return '\0';
			//? octal, hexadecimal, unicode code points?
		}
	}
	*q = p + 1;
	return *p;
}
void parseString(Lexer *lexer, c8 *p, i32 type, bool peek){
	c8 *start = p;
	c8 delim = *p++;
	u32 currentC = 0;
	while (*p != delim) {
		if(*p == '\r' || *p == '\n'){
			return ParseErrorTrigger(lexer, "Multi-line strings not supported.");
		}
		i32 n;
		if (*p == '\\') {
			c8 *q;
			n = parseChar(p, &q);
			if (n < 0) return TokenNew(lexer, T_Error, start, q, peek);
			p = q;
		} else {
			//todo? could speed this up by looping-while-not-backslash
			n = *p++;
		}
		currentC++;
	}
	lexer->lastTkn.u.s.str = start + 1;
	lexer->lastTkn.u.s.len = currentC;
	if(currentC == 0){
		return ParseErrorTrigger(lexer, "Empty string.");
	}
	return TokenNew(lexer, type, start, p, peek);
}
char* removeComment(Lexer* lexer, char* p, bool peek){
	c8 *start = p;
	p += 2;
	while (p != lexer->eof && (p[0] != '*' || p[1] != '/')) {
		++p;
		if (p != lexer->eof && p + 1 != lexer->eof && p[0] == '/' && p[1] == '*') p = removeComment(lexer, p, peek);
	}
	if (p == lexer->eof) {
		TokenNew(lexer, T_Error, start, p - 1, peek);
		return lexer->eof;
	}
	p += 2;
	ParsePointInfoArray* pPoints = lexer->parsePoints;
	if(pPoints){
		ParsePointInfo* arrHead = (ParsePointInfo*)&memory[pPoints->parsePoints];
		if(pPoints->count >= pPoints->size) {
			raiseDestruction(NULL, "ParsePointInfoArray full");
			return NULL;
		}
		if (!PPIalreadyThere(pPoints, start - lexer->fileBuffer)){
			arrHead[pPoints->count++] = (ParsePointInfo){
				.parsePoint = start - lexer->fileBuffer,
				.parseType = T_Comment,
			};
		}
	}
	return p;
}
void _TokenGetNext(Lexer *lexer, bool peek){
	if (lexer->lastTkn.id == T_Error) return;
	c8 *p = lexer->parsePoint;
	// Skip whitespace and comments
	for (;;) {
		while (p != lexer->eof && isspace(*p)) ++p;
		if (p != lexer->eof && p + 1 != lexer->eof && p[0] == '/' && p[1] == '*'){
			p = removeComment(lexer, p, peek);
			continue;
		}
		break;
	}
	if (p == lexer->eof) return TokenEOF(lexer);
	//! the language only permits letters and number in identifiers to reinforce camelCase (no underline '_')
	if (isalpha(*p)){
		i32 n = 0;
		lexer->lastTkn.u.s.str = p;
		do { ++n; } while (isalpha(p[n]) || isdigit(p[n]));
		lexer->lastTkn.u.s.len = n;
		if (p[n] == '(') return TokenNew(lexer, T_Fonc, p, p + n, peek);
		bool isPointer = false;
		while (p[n] == '*') {
			n++;
			isPointer = true;
		}
		if (isPointer) return TokenNew(lexer, T_Pointer, p, p + n - 1, peek);
		return TokenNew(lexer, T_Id, p, p + n - 1, peek);
	} else if (*p == '"') return parseString(lexer, p, T_Str, peek);
	else if (*p == '\''){
		c8 *start = p;
		lexer->lastTkn.u.inte = parseChar(p + 1, &p);
		if (lexer->lastTkn.u.inte < 0) return TokenNew(lexer, T_Error, start, start, peek);
		if (p == lexer->eof || *p != '\'') return TokenNew(lexer, T_Error, start, p, peek);
		return TokenNew(lexer, T_Char, start, p, peek);
	} else if (*p == '0' && p + 1 != lexer->eof && (p[1] == 'x' || p[1] == 'X')){
		c8 *q;
		lexer->lastTkn.u.inte = strtoll(p, &q, 16);
		if (isalpha(q[0])) return TokenNew(lexer, T_Error, q, q, peek);
		if (q == p + 2 || q == p) return TokenNew(lexer, T_Error, p - 2, p - 1, peek);
		return TokenNew(lexer, T_Int, p, q - 1, peek);
	} else if (isdigit(*p) || (p[0] == '-' && p + 1 != lexer->eof && isdigit(p[1]))){
		char *q = p;
		if (p[0] == '-') ++q;
		while (q != lexer->eof && isdigit(*q)) ++q;
		if (q != lexer->eof && (*q == '.' || *q == 'e' || *q == 'E')){
			lexer->lastTkn.u.flt = strtod(p, &q);
			if (isalpha(q[0])) return TokenNew(lexer, T_Error, q, q, peek);
			return TokenNew(lexer, T_Flt, p, q - 1, peek);
		} else {
			lexer->lastTkn.u.inte = strtoll(p, &q, 10);
			if (isalpha(q[0])) return TokenNew(lexer, T_Error, q, q, peek);
			return TokenNew(lexer, T_Int, p, q - 1, peek);
		}
	}
	if (!isalpha(*p) && !isdigit(*p) && *p != '(' && *p != '.' && *p != ')' && *p != '{' && *p != '}' && *p != '[' && *p != ']' && *p != '*' && *p != '&'){
		printf("Invalid character: %c\n", *p);
		return TokenNew(lexer, T_Error, p, p, peek);
	}
	return TokenNew(lexer, *p, p, p, peek); // Just a character
}
void putStringToBuffer(Lexer* l, c8* str, u32 strLen){
	c8* p = str, *temp;
	for (u32 i = 0; i < strLen; i++){
		c8ArrayAdd(&l->outStr, parseChar(p, &temp)); // NOTE: this parseChar is only here because the strings are kept with escape characters
		p = temp;
	}
}
void TokenStackInPrint(Lexer *l){
	if (l->lastTkn.id == T_Id || l->lastTkn.id == T_Pointer){
		putStringToBuffer(l, l->lastTkn.u.s.str, l->lastTkn.u.s.len);
	} else if (l->lastTkn.id == T_Fonc){
		putStringToBuffer(l, l->lastTkn.u.s.str, l->lastTkn.u.s.len);
		c8ArrayAdd(&l->outStr, '(');
	} else if (l->lastTkn.id == T_Str){
		c8ArrayAdd(&l->outStr, '\"');
		putStringToBuffer(l, l->lastTkn.u.s.str, l->lastTkn.u.s.len);
		c8ArrayAdd(&l->outStr, '\"');
	} else if (l->lastTkn.id == T_Char){
		c8ArrayAdd(&l->outStr, '\'');
		c8ArrayAdd(&l->outStr, l->lastTkn.u.inte);
		c8ArrayAdd(&l->outStr, '\'');
	} else if (l->lastTkn.id == T_Int){
		i32 length = snprintf(NULL, 0, "#%lld", l->lastTkn.u.inte);
		c8* intStr = alloca(length);
		sprintf(intStr, "#%lld", l->lastTkn.u.inte);
		putStringToBuffer(l, intStr, strlen(intStr));
	} else if (l->lastTkn.id == T_Flt){
		i32 length = snprintf(NULL, 0, "#%lf", l->lastTkn.u.flt);
		c8* fltStr = alloca(length);
		sprintf(fltStr, "#%lf", l->lastTkn.u.flt);
		putStringToBuffer(l, fltStr, strlen(fltStr));
	} else {
		if (l->lastTkn.id >= 0 && l->lastTkn.id < 256) c8ArrayAdd(&l->outStr, l->lastTkn.id);
		else {
			char* UT = "UnknownToken";
			putStringToBuffer(l, UT, strlen(UT));
		}
	}
	char* separator = " | ";
	putStringToBuffer(l, separator, strlen(separator));
}
void ParseMsgTrigger(Lexer* l, char* msg, char* msgType){
	SourceLocation loc;
	TokenGetSourceLocation(l, &loc);
	i32 length = snprintf(NULL, 0, "%s\nParse %s: %s Ln %u, Col %u", msg, msgType, l->fileName, loc.line, loc.column);
	c8* str = alloca(length);
	sprintf(str, "%s\nParse %s: %s Ln %u, Col %u", msg, msgType, l->fileName, loc.line, loc.column);
	puts(str);
}
//todo isso q eu vou fazer aki se pa tb tem q ser feito com o raiseDestruction com um bool abortInterpretation;
void ParseErrorTrigger(Lexer* l, char* msg){
	if(!l->parsePoints) { 
		ParseMsgTrigger(l, msg, "Error");
	} else {
		ParsePointInfoArray* pPoints = l->parsePoints;
		ParsePointInfo* arrHead = (ParsePointInfo*)&memory[pPoints->parsePoints];
		if(pPoints->count >= pPoints->size) return raiseDestruction(NULL, "ParsePointInfoArray full");
		if (!PPIalreadyThere(pPoints, l->parsePoint - l->fileBuffer)){
			arrHead[pPoints->count++] = (ParsePointInfo){
				.parsePoint = l->parsePoint - l->fileBuffer,
				.parseType = T_Error,
			};
		}
		SourceLocation loc;
		TokenGetSourceLocation(l, &loc);
		i32 length = snprintf(NULL, 0, "%s Parse Error: %s Ln %u, Col %u", msg, l->fileName, loc.line, loc.column);
		c8* str = alloca(length);
		if(l->errorCharBuffer->count + length > l->errorCharBuffer->size) return raiseDestruction(NULL, "errorCharBuffer full");
		sprintf(str, "%s Parse Error: %s Ln %u, Col %u", msg, l->fileName, loc.line, loc.column);
		char* charBufferStr = (char*)&memory[l->errorCharBuffer->array];
		memcpy(&charBufferStr[l->errorCharBuffer->count], str, length);
		l->errorCharBuffer->count += length;
	}
	l->abortCompilation = true;
}
void ParseWarningTrigger(Lexer* l, char* msg){ ParseMsgTrigger(l, msg, "Warning"); }
void TokenGetNext(Lexer *l){
	_TokenGetNext(l, false);
	if (l->lastTkn.id == T_Error) ParseErrorTrigger(l, "Error Already Found Before1");
}
void TokenPeek(Lexer* l){
	_TokenGetNext(l, true);
	if (l->lastTkn.id == T_Error) ParseErrorTrigger(l, "Error Already Found Before2");
}
void LexerInit(Lexer* l, c8* fileName, c8* fileBuffer, u64 fileSize, ParsePointInfoArray* parsePoints, arr* errorCharBuffer){
	l->fileBuffer = fileBuffer;
	l->fileName = fileName;
	l->parsePoint = fileBuffer;
	l->eof = fileBuffer + fileSize;
	l->parsePoints = parsePoints;
	l->errorCharBuffer = errorCharBuffer;
	l->abortCompilation = false;
	l->lastTkn = (Token){ 0 };
	l->lastCharLoc = NULL;
	l->firstCharLoc = NULL;
	if (!l->outStr.arr) c8ArrayNew(&l->outStr, 1024);
	else l->outStr.count = 0;
}
void TokenBufferPrint(Lexer* lex){ puts(lex->outStr.arr); }