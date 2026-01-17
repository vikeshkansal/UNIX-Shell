#include "../include/bg.h"

BackgroundJob **jobList = NULL;
int totalJobs = 0;

int compareJobs(const void *a, const void *b) {
  BackgroundJob *jobA = *(BackgroundJob **)a;
  BackgroundJob *jobB = *(BackgroundJob **)b;
  return strcmp(jobA->commmand, jobB->commmand);
}

void checkBackgroundProcesses() {
  for (int i = 0; i < totalJobs; i++) {
    int status;
    pid_t processExited = waitpid(jobList[i]->processId, &status, WNOHANG);
    if (processExited == 0)
      continue;
    if (WIFEXITED(status)) {
      printf("%s with pid %d exited normally\n", jobList[i]->commmand,
             jobList[i]->processId);
    } else {
      printf("%s with pid %d exited abnormally\n", jobList[i]->commmand,
             jobList[i]->processId);
    }
    BackgroundJob *temp = jobList[i];
    jobList[i] = jobList[totalJobs - 1];
    jobList[totalJobs - 1] = temp;
    totalJobs--;
    i--;
    free(jobList[totalJobs]->commmand);
    free(jobList[totalJobs]);
  }
}

char *generateCommandName(ASTNode *ast) {
  if (ast == NULL)
    return NULL;
  if (ast->type == ATOMIC_NODE) {

    char *commandName = malloc(sizeof(char) * 4096);
    commandName[0] = '\0'; // Initialize for strcat

    for (int i = 0; i < ast->data.atomicNode->tokens->length; i++) {
      strcat(commandName, ast->data.atomicNode->tokens->array[i].token);
      if (i < ast->data.atomicNode->tokens->length - 1) {
        strcat(commandName, " ");
      }
    }
    return commandName;
  }

  char *leftString = generateCommandName(ast->data.binaryNode->left);
  char *rightString = generateCommandName(ast->data.binaryNode->right);
  if (leftString == NULL || rightString == NULL)
    return NULL;

  char *operation = NULL;
  if (ast->type == AMPERSAND_NODE)
    operation = strdup(" & ");
  else if (ast->type == SEMICOLON_NODE)
    operation = strdup(" ; ");
  else if (ast->type == PIPE_NODE)
    operation = strdup(" | ");
  else
    return NULL;

  char *result =
      (char *)malloc(sizeof(char) * (strlen(leftString) + strlen(rightString) +
                                     strlen(operation) + 1));
  strcpy(result, leftString);
  strcat(result, operation);
  strcat(result, rightString);
  free(leftString);
  free(rightString);
  free(operation);
  return result;
}

BackgroundJob *createJobAppend(pid_t cpid, char *commandName, int status) {
  BackgroundJob *job = (BackgroundJob *)malloc(sizeof(BackgroundJob));
  job->processId = cpid;
  totalJobs++;
  job->jobNumber = totalJobs;
  job->status = status == 1 ? RUNNING : STOPPED;
  jobList = totalJobs == 1
                ? (BackgroundJob **)malloc(sizeof(BackgroundJob *))
                : realloc(jobList, totalJobs * sizeof(BackgroundJob *));
  jobList[totalJobs - 1] = job;
  job->commmand = strdup(commandName);

  status == 1 ? printf("Started background job %d with PID %d\n",
                       job->jobNumber, job->processId)
              : printf("[%d] Stopped %s\n", job->jobNumber, job->commmand);
  return job;
}

void activities() {
  qsort(jobList, totalJobs, sizeof(BackgroundJob *), compareJobs);
  for (int i = 0; i < totalJobs; i++) {
    printf("[%d] : %s - ", jobList[i]->processId, jobList[i]->commmand);
    jobList[i]->status == RUNNING ? printf("Running\n") : printf("Stopped\n");
  }
}

int ping(ASTNode *ast) {

  if (ast->data.atomicNode->argc < 3) {
    printf("Invalid syntax!\n");
    return -1;
  }

  pid_t pid = stringToInt(ast->data.atomicNode->argv[1]);
  int signalNumber = stringToInt(ast->data.atomicNode->argv[2]);
  if (signalNumber < 0) {
    printf("Invalid syntax!\n");
    return -1;
  }
  signalNumber = signalNumber % 32;
  for (int i = 0; i < totalJobs; i++) {
    if (jobList[i]->processId == pid) {
      kill(-pid, signalNumber);
      if (errno == ESRCH || errno == EINVAL || errno == EPERM) {
        printf("Error sending signal to process %d\n", pid);
        return -1;
      } else {
        printf("Sent signal %d to process with pid %d\n", signalNumber, pid);
        if (signalNumber == SIGTSTP)
          jobList[i]->status = STOPPED;
        else if (signalNumber == SIGCONT)
          jobList[i]->status = RUNNING;
        return 0;
      }
    }
  }

  printf("No such process found!\n");
  return 0;
}

int fg(ASTNode *ast) {
  if (ast->data.atomicNode->argc > 2) {
    printf("Invalid Syntax!\n");
    return -1;
  }
  int jobNumber;
  if (ast->data.atomicNode->argc == 1) {
    int max = 0;
    for (int i = 0; i < totalJobs; i++) {
      if (jobList[i]->jobNumber > max) {
        max = jobList[i]->jobNumber;
      }
    }
    jobNumber = max;
  } else {
    jobNumber = atoi(ast->data.atomicNode->argv[1]);
  }

  int found = 0;
  int jobIndex = 0;
  for (int i = 0; i < totalJobs; i++) {
    if (jobList[i]->jobNumber == jobNumber) {
      found = 1;
      jobIndex = i;
      break;
    }
  }

  if (!found) {
    printf("No such job\n");
    return -1;
  }

  int pid = jobList[jobIndex]->processId;
  printf("%s\n", jobList[jobIndex]->commmand);
  tcsetpgrp(STDIN_FILENO, pid);
  if (jobList[jobIndex]->status == STOPPED) {
    kill(-pid, SIGCONT);
    jobList[jobIndex]->status = RUNNING;
  }
  int status;
  waitpid(pid, &status, WUNTRACED);
  tcsetpgrp(STDIN_FILENO, getpgrp());
  if (WIFSTOPPED(status)) {
    jobList[jobIndex]->status = STOPPED;
    printf("[%d] Stopped %s\n", jobNumber, jobList[jobIndex]->commmand);
    return 0;
  }
  // remove the job
  BackgroundJob *temp = jobList[jobIndex];
  jobList[jobIndex] = jobList[totalJobs - 1];
  jobList[totalJobs - 1] = temp;
  totalJobs--;
  free(jobList[totalJobs]->commmand);
  free(jobList[totalJobs]);
  return 0;
}

int bg(ASTNode *ast) {
  if (ast->data.atomicNode->argc > 2) {
    printf("Invalid Syntax!\n");
    return -1;
  }
  int jobNumber;
  if (ast->data.atomicNode->argc != 2) {
    printf("Invalid Syntax!\n");
    return -1;
  }
  jobNumber = atoi(ast->data.atomicNode->argv[1]);

  int found = 0;
  int jobIndex = 0;
  for (int i = 0; i < totalJobs; i++) {
    if (jobList[i]->jobNumber == jobNumber) {
      found = 1;
      jobIndex = i;
      break;
    }
  }
  if (!found) {
    printf("No such job\n");
    return -1;
  }
  if (jobList[jobIndex]->status == RUNNING) {
    printf("Job already running\n");
    return -1;
  }

  int pid = jobList[jobIndex]->processId;
  char *commandName = jobList[jobIndex]->commmand;
  kill(-pid, SIGCONT);
  jobList[jobIndex]->status = RUNNING;
  printf("[%d] %s &\n", jobNumber, commandName);
  return 0;
}
