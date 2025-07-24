#include "sodUtils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>
#include <stdarg.h>
#include <vadefs.h>
#define LOG_BUF_SIZE (32768)

FILE* logFile = NULL;
bool loggingEnabled = false;
char logBuf[LOG_BUF_SIZE];
u32 logBufCount = 0;
void printLog(){
  fprintf(logFile, "%s", logBuf);
  logBufCount = 0;
  logBuf[0] = '\0';
}
void printLogAndClean(){
  printLog();
  // to be honest this isn't really necessary since the OS already does this
  fclose(logFile);
}
void printLogForSignal(int signal){
  printLogAndClean();
}
void attachStrToLog(char* str){
  u32 strLen = strlen(str);
  if (strLen >= LOG_BUF_SIZE)
    RaiseError("Log message too long");
  if (logBufCount + strLen >= LOG_BUF_SIZE){
    printLog();
  }
  memcpy(&logBuf[logBufCount], str, strLen);
  logBufCount += strLen;
  logBuf[logBufCount] = '\0';
}
bool enableLogging(){
  //todo make the logging also accept two variables that define the start line and end line
  //todo of the logging
  if (atexit(printLogAndClean) != 0){
    fprintf(stderr, "Failed to register logging function.\n");
    return 1;
  }
  logFile = fopen("log.txt", "w");
  if (!logFile) {
    fprintf(stderr, "Failed to open file for logging.\n");
    return 1;
  }
  signal(SIGABRT, printLogForSignal);
  signal(SIGSEGV, printLogForSignal);
  printf("Logging Enabled!\n");
  loggingEnabled = true;
  return 0;
}
// char* format is a string with characters that show which type of the next arg is:
// s for char*, u for unsigned, d for signed, c for char, f for float/double, l for long long signed, g for long long unsigned
void logging(char* format, ...){
  if (!loggingEnabled) return;

  va_list args;
  va_start(args, format);

  while(*format != '\0'){
    if (*format == 's'){
      char* str = va_arg(args, char*);
      attachStrToLog(str);
    } else if (*format == 'u'){
      u32 num = va_arg(args, u32);
      i32 length = snprintf(NULL, 0, "%u", num);
      char* str = alloca(length);
      sprintf(str, "%u", num);
      attachStrToLog(str);
    } else if (*format == 'd'){
      i32 num = va_arg(args, i32);
      i32 length = snprintf(NULL, 0, "%d", num);
      char* str = alloca(length);
      sprintf(str, "%d", num);
      attachStrToLog(str);
    } else if (*format == 'c'){
      int character = va_arg(args, int);
      char str[2];
      str[0] = character;
      str[1] = '\0';
      attachStrToLog(str);
    } else if (*format == 'f'){
      f64 num = va_arg(args, f64);
      i32 length = snprintf(NULL, 0, "%.2lf", num);
      char* str = alloca(length);
      sprintf(str, "%.2lf", num);
      attachStrToLog(str);
    } else if (*format == 'l'){
      i64 num = va_arg(args, i64);
      i32 length = snprintf(NULL, 0, "%lld", num);
      char* str = alloca(length);
      sprintf(str, "%lld", num);
      attachStrToLog(str);
    } else if (*format == 'g'){
      u64 num = va_arg(args, u64);
      i32 length = snprintf(NULL, 0, "%llu", num);
      char* str = alloca(length);
      sprintf(str, "%llu", num);
      attachStrToLog(str);
    } else {
      RaiseError("Wrong format in logging");
    }
    format++;
    va_end(args);
  }
}