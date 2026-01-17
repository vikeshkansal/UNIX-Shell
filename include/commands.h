#ifndef COMMANDS_H
#define COMMANDS_H
#include "hop.h"
#include "parser.h"
#include "reveal.h"
#include "log.h"
#include "bg.h"
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>

// function handlers
int hopHandler(ASTNode *ast, int isBackground);
int revealHandler(ASTNode *ast);
int logHandler(ASTNode *ast, int isBackground);
int activitiesHandler(ASTNode *ast);
int pingHandler(ASTNode *ast);
int externalCommandHandler(ASTNode *ast);

// function to cleanup redirection
void cleanup(int stdinCopy, int stdoutCopy, int inputRedirFD,
             int outputRedirFD);
int redirection(ASTNode *ast, int *inputFD, int *outputFD, int *stdinc,
                int *stdoutc);

// AST processing functions
int processAtomicNode(ASTNode *ast, int isBackground, int gpid);
int processPipeNode(ASTNode *ast, int isBackground, int gpid);
int processAST(ASTNode *ast, int isBackground, int gpid);

// ** FUNCTION DECLARATIONS END **

#endif
