#ifndef LOGGING_H
#define LOGGING_H
#include <stdbool.h>
bool enableLogging();
void logging(char* format, ...);
#define strToCStr(newStrName, str, strLen) \
	char* newStrName = alloca(strLen + 1); \
	memcpy(newStrName, str, strLen); \
	newStrName[strLen] = '\0';
#define pointerLevelCStr(pointerLevelStrName, pointerLevel) \
	char* pointerLevelStrName = alloca(pointerLevel + 1); \
	memset(pointerLevelStrName, '*', pointerLevel); \
	pointerLevelStrName[pointerLevel] = '\0';
#endif