#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define INVALID 0
#define VALID 1

typedef enum {
    WORD,
    PIPE,
    REDIRECT_IN,
    REDIRECT_OUT,
    AMPERSAND,
    SEMICOLON
} tokenType;

typedef struct {
    char *token;
    tokenType type;
} Token;

typedef struct {
    Token *array;
    int length;
} TokSeq;

TokSeq *tokenizer(char *inputSequence);
void freeTokenSequence(TokSeq *tokenSequence);
void printTokens(TokSeq *tokenSequence);
#endif
