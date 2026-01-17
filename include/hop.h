#ifndef HOP_N
#define HOP_N
#include "input.h"
#include "tokenizer.h"
#include "parser.h"
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
extern int hopCalled;
extern char previousWD[PATH_MAX + 1];
int hop(ASTNode* atomicNode);
#endif
