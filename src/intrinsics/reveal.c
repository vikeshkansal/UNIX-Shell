#include "../../include/reveal.h"

int compare(const void *a, const void *b) {
  struct dirent *directoryA = *(struct dirent **)a;
  struct dirent *directoryB = *(struct dirent **)b;
  return (strcmp(directoryA->d_name, directoryB->d_name));
}

struct dirent **sortDirectories(char *path, int *length) {
  DIR *directory = opendir(path);
  if (directory == NULL) {
    *length = 1;
    return NULL;
  }
  struct dirent *directoryEntry;
  int count = 0;
  while ((directoryEntry = readdir(directory)) != NULL) {
    count++;
  }

  struct dirent **directoryArray =
      (struct dirent **)malloc(sizeof(struct dirent *) * count);

  rewinddir(directory);
  int directoryIndex = 0;
  while ((directoryEntry = readdir(directory)) != NULL) {
    directoryArray[directoryIndex] =
        (struct dirent *)malloc(sizeof(struct dirent));
    strcpy(directoryArray[directoryIndex]->d_name, directoryEntry->d_name);
    directoryArray[directoryIndex]->d_ino = directoryEntry->d_ino;
    directoryArray[directoryIndex]->d_off = directoryEntry->d_off;
    directoryArray[directoryIndex]->d_reclen = directoryEntry->d_reclen;
    directoryArray[directoryIndex++]->d_type = directoryEntry->d_type;
  }
  qsort(directoryArray, count, sizeof(directoryArray[0]), compare);
  closedir(directory);
  *length = count;
  return directoryArray;
}

int printDirectories(char *path, int a, int l) {
  int length = 0;
  struct dirent **directoryArray = sortDirectories(path, &length);
  if (directoryArray == NULL)
    return -4;
  for (int i = 0; i < length; i++) {
    if (directoryArray[i]->d_name[0] == '.') {
      if (a == 1)
        printf("%s", directoryArray[i]->d_name);
      else
        continue;
    } else
      printf("%s", directoryArray[i]->d_name);
    if (l == 1)
      printf("\n");
    else
      printf(" ");
  }
  if (!l)
    printf("\n");
  return 0;
}

int reveal(ASTNode *node) {
  int a = 0;
  int l = 0;

  for (int i = 1; i < node->data.atomicNode->argc - 1; i++) {
    if (node->data.atomicNode->argv[i][0] != '-')
      return -5;
    if (node->data.atomicNode->argv[i][1] == '\0')
      return -5;
    for (int j = 1; j < (int)strlen(node->data.atomicNode->argv[i]); j++) {
      if (node->data.atomicNode->argv[i][j] == 'a')
        a = 1;
      else if (node->data.atomicNode->argv[i][j] == 'l')
        l = 1;
      else
        return -5;
    }
  }

  if (node->data.atomicNode->argc == 1)
    return printDirectories(".", a, l);
  else if (strcmp(node->data.atomicNode->argv[node->data.atomicNode->argc - 1],
                  "-") == 0) {
    if (hopCalled == 1)
      return printDirectories(previousWD, a, l);
    else
      return -4;
  } else if (node->data.atomicNode->argv[node->data.atomicNode->argc - 1][0] ==
             '-') {
    char *flags =
        strdup(node->data.atomicNode->argv[node->data.atomicNode->argc - 1]);
    int length = strlen(flags);
    for (int i = 1; i < length; i++) {
      if (flags[i] == 'a')
        a = 1;
      else if (flags[i] == 'l')
        l = 1;
      else
        return -4;
    }
    return printDirectories(".", a, l);
  }

  else {
    char *path =
        strdup(node->data.atomicNode->argv[node->data.atomicNode->argc - 1]);
    if (path[0] == '~') {
      char *correctedPath = strdup(homeDirectory);
      strcat(correctedPath,
             node->data.atomicNode->argv[node->data.atomicNode->argc - 1] + 1);
      path = correctedPath;
    }
    return printDirectories(path, a, l);
  }
}
