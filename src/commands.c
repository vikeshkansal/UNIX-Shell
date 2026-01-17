#include "../include/commands.h"

// FUNCTION HANDLERS
int hopHandler(ASTNode *ast, int isBackground) {

  if (isBackground) {
    pid_t cpid = fork();
    if (cpid == 0) {

      int devNull = open("/dev/null", O_RDONLY);
      dup2(devNull, STDIN_FILENO);
      close(devNull);
      if (hop(ast) == -1) {
        perror("No such directory!\n");
        exit(-3);
      }
      exit(0);
    } else
      createJobAppend(cpid, generateCommandName(ast), 1);

  } else {
    if (hop(ast) == -1) {
      perror("No such directory!\n");
      return -3;
    }
  }
  return 0;
}

int revealHandler(ASTNode *ast) {

  int returnValue = reveal(ast);
  if (returnValue == -4)
    printf("No such directory!\n");
  else if (returnValue == -5)
    printf("reveal: Invalid Syntax!\n");
  return returnValue;
}

int logHandler(ASTNode *ast, int isBackground) {

  if (isBackground) {
    pid_t cpid = fork();
    if (cpid == 0) {

      // signal(SIGINT, SIG_DFL);
      int devNull = open("/dev/null", O_RDONLY);
      dup2(devNull, STDIN_FILENO);
      close(devNull);

      if (ast->data.atomicNode->argc == 1) {
        printLog(ast);
        exit(0);
      }

      else if (strcmp(ast->data.atomicNode->argv[1], "purge") == 0) {
        if (ast->data.atomicNode->argv[2] != NULL) {
          printf("log: Invalid Syntax!\n");
          exit(-3);
        }
        int logFD = open("/tmp/log.txt", O_TRUNC | O_CREAT | O_WRONLY, 0777);
        close(logFD);
        return 0;
      }

      char *command = logFunction(ast);
      if (command == NULL)
        exit(-1);
      TokSeq *tokens = tokenizer(command);
      ASTNode *newAST = parseShellCmd(tokens, 0, tokens->length - 1);
      int returnValue = processAST(newAST, 0, getpgrp());
      exit(returnValue);
    } else {
      createJobAppend(cpid, generateCommandName(ast), 1);
      return 0;
    }
  } else {

    if (ast->data.atomicNode->argc == 1) {
      printLog(ast);
      return 0;
    }

    else if (strcmp(ast->data.atomicNode->argv[1], "purge") == 0) {
      if (ast->data.atomicNode->argv[2] != NULL) {
        printf("log: Invalid Syntax!\n");
        return -3;
      }
      int logFD = open("/tmp/log.txt", O_TRUNC | O_CREAT | O_WRONLY, 0777);
      close(logFD);
      return 0;
    }
    char *command = logFunction(ast);
    if (command == NULL)
      return -1;
    TokSeq *tokens = tokenizer(command);
    ASTNode *newAST = parseShellCmd(tokens, 0, tokens->length - 1);
    int returnValue = processAST(newAST, 0, getpgrp());
    return returnValue;
  }
}

int activitiesHandler(ASTNode *ast) {
  activities();
  return 0;
}

int pingHandler(ASTNode *ast) { return ping(ast); }

int externalCommandHandler(ASTNode *ast) {
  execvp(ast->data.atomicNode->argv[0], ast->data.atomicNode->argv);
  printf("Command not found!\n");
  return -2;
}

// FUNCTION HANDLERS END

void cleanup(int stdinCopy, int stdoutCopy, int inputRedirFD,
             int outputRedirFD) {
  dup2(stdoutCopy, STDOUT_FILENO);
  close(stdoutCopy);
  dup2(stdinCopy, STDIN_FILENO);
  close(stdinCopy);
  if (inputRedirFD != -1)
    close(inputRedirFD);
  if (outputRedirFD != -1)
    close(outputRedirFD);
}

int redirection(ASTNode *ast, int *inputFD, int *outputFD, int *stdinc,
                int *stdoutc) {
  int stdinCopy = *stdinc;
  int stdoutCopy = *stdoutc;
  int inputRedirFD = *inputFD;
  int outputRedirFD = *outputFD;
  if (ast->data.atomicNode->inputFile != NULL) {
    inputRedirFD = open(ast->data.atomicNode->inputFile, O_RDONLY);
    dup2(inputRedirFD, STDIN_FILENO);
  }
  if (inputRedirFD == -1 && ast->data.atomicNode->inputFile != NULL) {
    perror("No such file or directory\n");
    cleanup(stdinCopy, stdoutCopy, inputRedirFD, outputRedirFD);
    return -6;
  }
  if (ast->data.atomicNode->outputFile != NULL) {
    if (ast->data.atomicNode->outputAppend)
      outputRedirFD = open(ast->data.atomicNode->outputFile,
                           O_WRONLY | O_APPEND | O_CREAT, 0777);
    else
      outputRedirFD = open(ast->data.atomicNode->outputFile,
                           O_WRONLY | O_TRUNC | O_CREAT, 0777);
    dup2(outputRedirFD, STDOUT_FILENO);
  }

  if (outputRedirFD == -1 && ast->data.atomicNode->outputFile != NULL) {
    perror("Unable to create file for writing\n");
    if (inputRedirFD != -1)
      close(inputRedirFD);
    cleanup(stdinCopy, stdoutCopy, inputRedirFD, outputRedirFD);
    return -7;
  }
  return 0;
}

int processAtomicNode(ASTNode *ast, int isBackground, int gpid) {

  int status = 0;
  int stdinCopy = dup(STDIN_FILENO);
  int stdoutCopy = dup(STDOUT_FILENO);
  int inputRedirFD = -1;
  int outputRedirFD = -1;

  int redirectionResult =
      redirection(ast, &inputRedirFD, &outputRedirFD, &stdinCopy, &stdoutCopy);
  if (redirectionResult != 0) {
    return redirectionResult;
  }

  if (strcmp(ast->data.atomicNode->argv[0], "hop") == 0) {
    status = hopHandler(ast, isBackground);
  } else if (strcmp(ast->data.atomicNode->argv[0], "exit") == 0) {
    status = 100;
  } else if (strcmp(ast->data.atomicNode->argv[0], "log") == 0) {
    status = logHandler(ast, isBackground);
  } else if (strcmp(ast->data.atomicNode->argv[0], "fg") == 0) {
    status = fg(ast);
  } else if (strcmp(ast->data.atomicNode->argv[0], "bg") == 0) {
    status = bg(ast);
  } else {
    pid_t cpid = fork();
    if (cpid == 0) {
      setpgid(0, gpid);
      signal(SIGINT, SIG_DFL);
      signal(SIGTSTP, SIG_DFL);
      if (isBackground) {
        int devNull = open("/dev/null", O_RDONLY);
        dup2(devNull, STDIN_FILENO);
        close(devNull);
      }
      if (strcmp(ast->data.atomicNode->argv[0], "reveal") == 0) {
        status = revealHandler(ast);
      } else if (strcmp(ast->data.atomicNode->argv[0], "activities") == 0) {
        status = activitiesHandler(ast);
      } else if (strcmp(ast->data.atomicNode->argv[0], "ping") == 0) {
        status = pingHandler(ast);
      } else {
        status = externalCommandHandler(ast);
      }
      exit(status);
    } else {
      if (isBackground == 0) {
        if (gpid == 0) {
          setpgid(cpid, cpid);
          tcsetpgrp(STDIN_FILENO, cpid);
          waitpid(cpid, &status, WUNTRACED);
          tcsetpgrp(STDIN_FILENO, getpgrp());
          if (WIFEXITED(status)) {
            status = WEXITSTATUS(status);
          } else if (WIFSTOPPED(status)) {
            createJobAppend(cpid, generateCommandName(ast), 0);
            status = 0;
          } else if (WIFSIGNALED(status)) {
            status = 0;
          } else {
            status = -1;
          }
        } else {
          setpgid(cpid, gpid);
          waitpid(cpid, &status, WUNTRACED);
          if (WIFEXITED(status))
            status = WEXITSTATUS(status);
        }
      } else {
        setpgid(cpid, cpid);
        createJobAppend(cpid, generateCommandName(ast), 1);
      }
    }
  }
  cleanup(stdinCopy, stdoutCopy, inputRedirFD, outputRedirFD);
  return status;
}

int processPipeNode(ASTNode *ast, int isBackground, int gpid) {

  pid_t cpid = fork();
  if (cpid == 0) {
    setpgid(0, gpid);
    int pipelinePID = getpgrp();
    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    if (isBackground) {
      int devNull = open("/dev/null", O_RDONLY);
      dup2(devNull, STDIN_FILENO);
      close(devNull);
    }

    int pipefd[2];
    if (pipe(pipefd) == -1) {
      perror("pipe");
      exit(EXIT_FAILURE);
    }
    pid_t cpidLeft;
    cpidLeft = fork();
    if (cpidLeft == 0) {
      setpgid(0, pipelinePID);
      close(pipefd[0]);
      dup2(pipefd[1], STDOUT_FILENO);
      close(pipefd[1]);
      int returnValue = processAST(ast->data.binaryNode->left, 0, pipelinePID);
      exit(returnValue);
    }
    setpgid(cpidLeft, pipelinePID);

    pid_t cpidRight;
    cpidRight = fork();
    if (cpidRight == 0) {
      setpgid(0, pipelinePID);
      close(pipefd[1]);
      dup2(pipefd[0], STDIN_FILENO);
      close(pipefd[0]);
      int returnValue = processAST(ast->data.binaryNode->right, 0, pipelinePID);
      exit(returnValue);
    }
    setpgid(cpidRight, pipelinePID);

    close(pipefd[0]);
    close(pipefd[1]);

    waitpid(cpidLeft, NULL, 0);
    waitpid(cpidRight, NULL, 0);
    exit(0);
  } else {
    {
      if (gpid == 0)
        setpgid(cpid, cpid);
      else
        setpgid(cpid, gpid);
    }
    if (isBackground == 0) {
      tcsetpgrp(STDIN_FILENO, cpid);
      int status;
      waitpid(cpid, &status, WUNTRACED);
      tcsetpgrp(STDIN_FILENO, getpgrp());
      if (WIFSTOPPED(status)) {
        createJobAppend(cpid, generateCommandName(ast), 0);
      }
    } else {
      createJobAppend(cpid, generateCommandName(ast), 1);
    }
  }
  return 0;
}

int processAST(ASTNode *ast, int isBackground, int gpid) {
  if (ast == NULL) {
    return 0;
  } else if (ast->type == ATOMIC_NODE) {
    return processAtomicNode(ast, isBackground, gpid);
  } else if (ast->type == PIPE_NODE) {
    return processPipeNode(ast, isBackground, gpid);
  } else if (ast->type == AMPERSAND_NODE) {
    int leftResult = processAST(ast->data.binaryNode->left, 1, gpid);
    int rightResult =
        processAST(ast->data.binaryNode->right, isBackground, gpid);
    return leftResult == -1 ? leftResult : rightResult;
  } else if (ast->type == SEMICOLON_NODE) {
    int leftResult = processAST(ast->data.binaryNode->left, 0, gpid);
    if (leftResult != 0)
      return leftResult;
    return processAST(ast->data.binaryNode->right, isBackground, gpid);
  }
  return 0;
}
