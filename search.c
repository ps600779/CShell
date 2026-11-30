#include "search.h"
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int dfsDir(char *target, char *path) {
  DIR *dir;
  struct stat statbuf;
  struct dirent *dp;

  dir = opendir(path);

  if (dir == NULL) {
    perror("ls: opendir");
    return 0;
  }

  while ((dp = readdir(dir)) != NULL) {

    if (fstatat(dirfd(dir), dp->d_name, &statbuf, AT_SYMLINK_NOFOLLOW) == -1) {
      perror(dp->d_name);
      continue;
    }

    if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0) {
      continue;
    }

    if (strcmp(target, dp->d_name) == 0) {
      closedir(dir);
      return 1;
    }

    if (S_ISDIR(statbuf.st_mode)) {
      if (dfsDir(target, dp->d_name)) {
        closedir(dir);
        return 1;
      }
    }
  }
  closedir(dir);
  return 0;
}

int searchHandler(Command *cmd) {

  if (cmd->argc != 2) {
    fprintf(stderr, "serach: this command should only have 1 arguments\n");
    return EXIT_FAILURE;
  }

  char *target = cmd->argv[1];

  char *path = ".";

  int found = dfsDir(target, path);

  if (found) {
    printf("True\n");
  } else {
    printf("False\n");
  }

  return EXIT_SUCCESS;
}
