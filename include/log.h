#ifndef LOG_H
#define LOG_H
#include "parser.h"
#include "tokenizer.h"
#include <ctype.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void printLog(ASTNode *ast);
int stringToInt(char *word);
void appendLog(TokSeq *tokens, char *input);
char *logFunction(ASTNode *ast);
#endif
