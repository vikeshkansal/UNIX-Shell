#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>

#include "tokenizer.h"

typedef enum {
  ATOMIC_NODE,
  PIPE_NODE,
  AMPERSAND_NODE,
  SEMICOLON_NODE
} NodeType;

typedef struct AtomicNode {
  char *inputFile;
  char *outputFile;
  int outputAppend;
  char **argv;
  int argc;
  TokSeq *tokens;
} AtomicNode;

struct BinaryNode;

typedef struct ASTNode {
  NodeType type;
  union {
    AtomicNode *atomicNode;
    struct BinaryNode *binaryNode;
  } data;
} ASTNode;

typedef struct BinaryNode {
  ASTNode *right;
  ASTNode *left;
} BinaryNode;

ASTNode *parseShellCmd(TokSeq *tokenSequence, int startIndex, int endIndex);
ASTNode *parseCmdGroup(TokSeq *tokenSequence, int startIndex, int endIndex);
ASTNode *parseAtomic(TokSeq *tokenSequence, int startIndex, int endIndex);

#endif
