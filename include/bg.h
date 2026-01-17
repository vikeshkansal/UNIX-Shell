#ifndef BG_H
#define BG_H

#include "hop.h"
#include "parser.h"
#include "reveal.h"
#include "log.h"
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>

typedef enum {
	RUNNING,
	STOPPED
} Status;

typedef struct BackgroundJob {
	pid_t processId;
	int jobNumber;
	Status status;
	char *commmand;
}BackgroundJob;

extern BackgroundJob **jobList;
extern int totalJobs;

// background job functions
void checkBackgroundProcesses();
char *generateCommandName(ASTNode *ast);
BackgroundJob *createJobAppend(pid_t cpid, char *commandName, int status);
int compareJobs(const void *a, const void *b);
void activities();
int ping(ASTNode *ast);
int fg(ASTNode *ast);
int bg(ASTNode *ast);

#endif
