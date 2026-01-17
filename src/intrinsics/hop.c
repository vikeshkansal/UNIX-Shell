#include "../../include/hop.h"

char previousWD[PATH_MAX + 1];
int hopCalled = 0;

int hop(ASTNode *node) {

  int result = 0;
  int argIndex = 1;
  if(node->data.atomicNode->argc == 1)
  {
	  getcwd(previousWD, sizeof(previousWD));
	  result = chdir(homeDirectory);
	  hopCalled = 1;
  }
  while (argIndex < node->data.atomicNode->argc) {
    if (node->data.atomicNode->argv[argIndex][0] == '~') {
      char *correctedPath = strdup(homeDirectory);
      strcat(correctedPath, node->data.atomicNode->argv[argIndex] + 1);
      getcwd(previousWD, sizeof(previousWD));
      result = chdir(correctedPath);
      hopCalled = 1;

    } else if (strcmp(node->data.atomicNode->argv[argIndex], "-") == 0) {
      if (hopCalled == 0) {
        // do nothing
      } else {
        char cwd[PATH_MAX + 1];
        getcwd(cwd, sizeof(cwd));
        result = chdir(previousWD);
        strcpy(previousWD, cwd);
      }
    } else {
      getcwd(previousWD, sizeof(previousWD));
      result = chdir(node->data.atomicNode->argv[argIndex]);
      hopCalled = 1;
    }
    argIndex++;
    if (result == -1) {
      break;
    }
  }
  return result;
}
