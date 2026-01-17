#include "../include/commands.h"
#include "../include/input.h"
#include "../include/log.h"
#include "../include/parser.h"
#include "../include/tokenizer.h"
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

void sigintHandler() { write(STDOUT_FILENO, "\n", 1); }
void sigstopHandler() { write(STDOUT_FILENO, "\n", 1); }
char homeDirectory[PATH_MAX + 1];

void printPrompt() {
  // SYSTEM NAME & USER NAME
  char hostName[HOST_NAME_MAX + 1];
  gethostname(hostName, sizeof(hostName));
  char *userName = getlogin();
  // DIRECTORY NAMES
  char cwd[PATH_MAX + 1];
  getcwd(cwd, sizeof(cwd));
  if (strcmp(homeDirectory, cwd) == 0) {
    printf("<%s@%s:~> ", userName, hostName);
  } else {
    char *p = strstr(cwd, homeDirectory);
    if (p)
      printf("<%s@%s:~/%s> ", userName, hostName,
             cwd + strlen(homeDirectory) + 1);
    else
      printf("<%s@%s:%s> ", userName, hostName, cwd);
  }
}

int main() {

  pid_t shellPid = getpid();
  setpgid(shellPid, shellPid);
  tcsetpgrp(STDIN_FILENO, shellPid);
  signal(SIGTTOU, SIG_IGN);
  signal(SIGTTIN, SIG_IGN);

  struct sigaction sa;
  sa.sa_handler = sigintHandler;
  sigaction(SIGINT, &sa, NULL);
  struct sigaction sa2;
  sa2.sa_handler = sigstopHandler;
  sigaction(SIGTSTP, &sa2, NULL);

  getcwd(homeDirectory, sizeof(homeDirectory));
  while (1) {

    printPrompt();

    char *input = NULL;
    size_t size = 0;
    int len = getline(&input, &size, stdin);
    if (len == -1) {
      clearerr(stdin);
      free(input);
      checkBackgroundProcesses();
      if (errno == EINTR)
        continue;

      for (int i = 0; i < totalJobs; i++) {
        kill(jobList[i]->processId, SIGKILL);
      }
      //
      break;
    }
    if (len == 1 && input[0] == '\n') {
      free(input);
      checkBackgroundProcesses();
      continue;
    }
    if (len > 0 && input[len - 1] == '\n')
      input[len - 1] = '\0';

    TokSeq *tokenSequence = tokenizer(input);
    // printTokens(tokenSequence);
    checkBackgroundProcesses();
    ASTNode *ast = parseShellCmd(tokenSequence, 0, tokenSequence->length - 1);
    if (ast == NULL) {
      printf("Invalid Syntax!\n");
      continue;
    }
    // printf("The syntax is valid.\n");
    appendLog(tokenSequence, input);

    int returnVal = processAST(ast, 0, 0);
    if (returnVal == -1)
      printf("Invalid command!\n");
    else if (returnVal == -3) {
      // hop failed, error already printed

    } else if (returnVal == -4) {
      // reveal failed, error already printed
    } else if (returnVal == 100)
      break;
  }
  printf("logout\n");
  return 0;
}
