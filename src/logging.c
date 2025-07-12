#include "sodUtils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>
#define LOG_BUF_SIZE (8192)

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
void logging(char *str) {
  if (!loggingEnabled) return;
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
  return 0;
}