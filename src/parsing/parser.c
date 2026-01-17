#include "../../include/parser.h"
#include <fcntl.h>
#include <unistd.h>

ASTNode *parseShellCmd(TokSeq *tokenSequence, int startIndex, int endIndex) {

  if (startIndex > endIndex)
    return NULL;

  int i = endIndex;
  if (endIndex == tokenSequence->length - 1 &&
      tokenSequence->array[endIndex].type == AMPERSAND) {
    ASTNode *leftChild = parseShellCmd(tokenSequence, startIndex, endIndex - 1);
    if (leftChild == NULL)
      return NULL;
    ASTNode *shellNode = (ASTNode *)malloc(sizeof(ASTNode));
    shellNode->type = AMPERSAND_NODE;
    shellNode->data.binaryNode = (BinaryNode *)malloc(sizeof(BinaryNode));
    shellNode->data.binaryNode->right = NULL;
    shellNode->data.binaryNode->left = leftChild;
    return shellNode;
  }

  while (i >= startIndex && tokenSequence->array[i].type != AMPERSAND &&
         tokenSequence->array[i].type != SEMICOLON) {
    i--;
  }
  if (i < startIndex) {
    return parseCmdGroup(tokenSequence, startIndex, endIndex);
  }

  ASTNode *rightChild = parseCmdGroup(tokenSequence, i + 1, endIndex);
  ASTNode *leftChild = parseShellCmd(tokenSequence, startIndex, i - 1);
  if (rightChild == NULL || leftChild == NULL) {
    rightChild ? free(leftChild) : free(rightChild);
    return NULL;
  }

  ASTNode *shellNode = (ASTNode *)malloc(sizeof(ASTNode));
  shellNode->type = (tokenSequence->array[i].type == AMPERSAND)
                        ? AMPERSAND_NODE
                        : SEMICOLON_NODE;
  shellNode->data.binaryNode = (BinaryNode *)malloc(sizeof(BinaryNode));
  shellNode->data.binaryNode->left = leftChild;
  shellNode->data.binaryNode->right = rightChild;
  return shellNode;
}

ASTNode *parseCmdGroup(TokSeq *tokenSequence, int startIndex, int endIndex) {

  if (startIndex > endIndex)
    return NULL;

  int i = endIndex;
  if (tokenSequence->array[i].type == PIPE)
    return NULL;
  while (i >= startIndex && tokenSequence->array[i].type != PIPE) {
    i--;
  }
  if (i < startIndex)
    return parseAtomic(tokenSequence, startIndex, endIndex);
  ASTNode *rightChild = parseAtomic(tokenSequence, i + 1, endIndex);
  ASTNode *leftChild = parseCmdGroup(tokenSequence, startIndex, i - 1);
  if (rightChild == NULL || leftChild == NULL) {
    rightChild ? free(leftChild) : free(rightChild);
    return NULL;
  }
  ASTNode *pipeNode = (ASTNode *)malloc(sizeof(ASTNode));
  pipeNode->type = PIPE_NODE;
  pipeNode->data.binaryNode = (BinaryNode *)malloc(sizeof(BinaryNode));
  pipeNode->data.binaryNode->right = rightChild;
  pipeNode->data.binaryNode->left = leftChild;
  return pipeNode;
}

ASTNode *parseAtomic(TokSeq *tokenSequence, int startIndex, int endIndex) {
  // printf("ATOMIC\n");
  // printf("Received tokens: ");
  // for (int i = startIndex; i < startIndex + tokenSequenceLength; i++)
  //   printf("Token: %s, ID: %d\n", tokenSequence->array[i].token,
  //          tokenSequence->array[i].type);

  if (startIndex > endIndex)
    return NULL;

  ASTNode *atomicNode = (ASTNode *)malloc(sizeof(ASTNode));
  atomicNode->type = ATOMIC_NODE;
  AtomicNode *node = (AtomicNode *)malloc(sizeof(AtomicNode));
  atomicNode->data.atomicNode = node;
  node->inputFile = NULL;
  node->outputFile = NULL;
  node->argv = NULL;
  node->argc = 0;
  node->outputAppend = 0;
  node->tokens = malloc(sizeof(TokSeq));
  node->tokens->length = endIndex - startIndex + 1;
  node->tokens->array = malloc(node->tokens->length * sizeof(Token));
  for (int i = 0; i < node->tokens->length; i++) {
    node->tokens->array[i].token =
        strdup(tokenSequence->array[startIndex + i].token);
    node->tokens->array[i].type = tokenSequence->array[startIndex + i].type;
  }
  int argc = 0;
  int tokenInd = startIndex;

  while (tokenInd <= endIndex) {
    if (tokenSequence->array[tokenInd].type != WORD &&
        tokenSequence->array[tokenInd].type != REDIRECT_IN &&
        tokenSequence->array[tokenInd].type != REDIRECT_OUT) {
      free(node);
      free(atomicNode);
      return NULL;
    }
    if (tokenSequence->array[tokenInd].type == REDIRECT_IN) {
      if (tokenInd + 1 <= endIndex &&
          tokenSequence->array[tokenInd + 1].type == WORD) {
        free(node->inputFile);
        node->inputFile = strdup(tokenSequence->array[tokenInd + 1].token);
      } else {
        free(node->inputFile);
        free(node->outputFile);
        free(node);
        free(atomicNode);
        return NULL;
      }
      tokenInd += 2;
    } else if (tokenSequence->array[tokenInd].type == REDIRECT_OUT) {
      if (tokenInd + 1 <= endIndex) {
        if (tokenSequence->array[tokenInd + 1].type == WORD) {
          free(node->outputFile);
          node->outputFile = strdup(tokenSequence->array[tokenInd + 1].token);
          node->outputAppend =
              (strcmp(tokenSequence->array[tokenInd].token, ">>") == 0) ? 1 : 0;
        } else {
          free(node->inputFile);
          free(node->outputFile);
          free(node);
          free(atomicNode);
          return NULL;
        }
      } else {
        free(node->inputFile);
        free(node->outputFile);
        free(node);
        free(atomicNode);
        return NULL;
      }
      tokenInd += 2;
    } else {
      argc++;
      if (argc == 1) {
        node->argv = (char **)malloc(sizeof(char *) * 2);
      } else {
        node->argv = realloc(node->argv, (argc + 1) * sizeof(char *));
      }
      node->argv[argc - 1] = strdup(tokenSequence->array[tokenInd].token);
      tokenInd++;
    }
  }
  if (argc == 0) {
    free(node->inputFile);
    free(node->outputFile);
    free(node);
    free(atomicNode);
    return NULL;
  }

  node->argv[argc] = NULL;
  node->argc = argc;
  // printf("Latest input redirection statement: %s,\nLatest output redirection
  // statement: %s\n",
  //        node->inputFile != NULL ? node->inputFile : "Nothing",
  //        node->outputFile != NULL ? node->outputFile : "Nothing");
  // printf("the arguments are: ");
  // for (int i = 0; i < argc; i++)
  //   printf("%s ", node->argv[i]);
  // printf("\n");
  return atomicNode;
}
