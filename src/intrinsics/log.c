#include "../../include/log.h"

int isNumber(char *word) {
  int length = strlen(word);
  for (int i = 0; i < length; i++) {
    if (!isdigit(word[i]))
      return 0;
  }
  return 1;
}

int stringToInt(char *word) {
  int length = strlen(word);
  int num = 0;
  for (int i = 0; i < length; i++)
    num = num * 10 + (word[i] - '0');
  return num;
}

int getFileLength() {
  char *filePath = strdup("/tmp/log.txt");
  int logFD = open(filePath, O_CREAT | O_RDONLY, 0666);
  int c;
  int lines = 0;
  int stdinCopy = dup(STDIN_FILENO);
  dup2(logFD, STDIN_FILENO);
  while ((c = getchar()) != EOF) {
    if (c == '\n')
      lines++;
  }
  dup2(stdinCopy, STDIN_FILENO);
  close(logFD);
  close(stdinCopy);
  clearerr(stdin);
  free(filePath);
  return lines;
}

char **readLog(int logLength) {
  char *filePath = strdup("/tmp/log.txt");
  int logFD = open(filePath, O_RDONLY, 0666);
  int stdinCopy = dup(STDIN_FILENO);
  dup2(logFD, STDIN_FILENO);
  char **previousCommands = malloc(sizeof(char *) * 15);
  for (int i = 0; i < 15; i++)
    previousCommands[i] = NULL;
  for (int i = 0; i < logLength; i++) {
    size_t size = 0;
    int len = getline(&previousCommands[i], &size, stdin);
    if (len > 0 && previousCommands[i][len - 1] == '\n')
      previousCommands[i][len - 1] = '\0';
  }
  close(logFD);
  dup2(stdinCopy, STDIN_FILENO);
  close(stdinCopy);
  clearerr(stdin);
  free(filePath);
  return previousCommands;
}

void appendLog(TokSeq *tokens, char *input) {
  int logLength = getFileLength();
  char *filePath = strdup("/tmp/log.txt");
  int stdoutCopy = dup(STDOUT_FILENO);

  // checking if log is part of the command
  for (int i = 0; i < tokens->length; i++) {
    if ((tokens->array[i].type == WORD) &&
        (strcmp(tokens->array[i].token, "log") == 0))
      return;
  }

  // no command has been put before this, file may not exist or may have been
  // purged
  if (logLength == 0) {
    int logFD = open(filePath, O_APPEND | O_CREAT | O_RDWR, 0666);
    dup2(logFD, STDOUT_FILENO);
    printf("%s\n", input);
    dup2(stdoutCopy, STDOUT_FILENO);
    free(input);
    logLength++;
    close(logFD);
    free(filePath);
    return;
  } else {
    char **previousCommands = readLog(logLength);
    if (strcmp(previousCommands[logLength - 1], input) == 0)
      return;
    if (logLength == 15) {
      char **newCommands = malloc(sizeof(char *) * logLength);
      for (int i = 0, j = 1; i < 14 && j < 15; i++, j++) {
        newCommands[i] = strdup(previousCommands[j]);
        free(previousCommands[j]);
      }
      newCommands[logLength - 1] = strdup(input);
      free(input);
      free(previousCommands[0]);
      free(previousCommands);
      int logFD = open(filePath, O_RDWR | O_TRUNC, 0666);
      dup2(logFD, STDOUT_FILENO);
      for (int i = 0; i < logLength; i++) {
        printf("%s\n", newCommands[i]);
        free(newCommands[i]);
      }
      free(newCommands);
      close(logFD);
      dup2(stdoutCopy, STDOUT_FILENO);
    } else {
      previousCommands[logLength] = strdup(input);
      logLength++;
      free(input);
      int logFD = open(filePath, O_RDWR | O_TRUNC, 0666);
      dup2(logFD, STDOUT_FILENO);
      for (int i = 0; i < logLength; i++) {
        printf("%s\n", previousCommands[i]);
        free(previousCommands[i]);
      }
      for (int i = logLength; i < logLength; i++)
        free(previousCommands[i]);
      free(previousCommands);
      close(logFD);
      dup2(stdoutCopy, STDOUT_FILENO);
    }
  }
  free(filePath);
}

void printLog(ASTNode *ast) {
  int logLength = getFileLength();
  if (logLength == 0) {
    return;
  }
  char **previousCommands = readLog(logLength);
  for (int i = 0; i < logLength; i++) {
    printf("%s\n", previousCommands[i]);
    free(previousCommands[i]);
  }
  free(previousCommands);
}

char *logFunction(ASTNode *ast) {
  int logLength = getFileLength();
  // purge has already been handled in commands.c
  if (ast->data.atomicNode->argc == 3 &&
      strcmp(ast->data.atomicNode->argv[1], "execute") == 0) {
    if (isNumber(ast->data.atomicNode->argv[2]) &&
        logLength >= stringToInt(ast->data.atomicNode->argv[2])) {
      {
        char **previousCommands = readLog(logLength);
        int index = stringToInt(ast->data.atomicNode->argv[2]);
        if (index < 1 || index > 15)
          return NULL;
        char *command = strdup(previousCommands[logLength - index]);
        for (int i = 0; i < logLength; i++)
          free(previousCommands[i]);
        free(previousCommands);
        return command;
      }
    }
    return NULL;
  } else {
    printf("log: Invalid Syntax!\n");
    return NULL;
  }
}
