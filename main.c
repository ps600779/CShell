#include <errno.h>
#define _PROGRAM_NAME "whoami"
// this is the comment to chek my github account
#include <errno.h>
#include <pwd.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "builtins.h"
#include "ls.h"
#include "parser.h"
#include "search.h"
#include "utils.h"

void executeExternalCommand(Command *cmd) {
  pid_t pid = fork();

  if (pid < 0) {
    perror("fork()");
    return;
  }
  // child process
  if (pid == 0) {
    execvp(cmd->argv[0], cmd->argv);

    perror(cmd->argv[0]);
    _exit(127);
  } else {
    // parent process
    if (cmd->is_background) {
      // backgroud process
      printf("[%d]\n", pid);
      fflush(stdout);
    } else {
      // foregroud process
      int status;
      pid_t result;

      do {
        result = waitpid(pid, &status, 0);
      } while (result == -1 && errno == EINTR);

      if (result == -1) {
        perror("waitpid()");
      }
    }
  }
}

// to identify in built commands
int isBuiltin(const char *command) {
  const char *builtins[] = {"cd",    "pwd",  "ls",    "echo",
                            "pinfo", "exit", "search"};
  int count = sizeof builtins / sizeof builtins[0];

  for (int i = 0; i < count; i++) {
    if (strcmp(command, builtins[i]) == 0) {
      return 1;
    }
  }

  return 0;
}

int main(void) {
  char userName[256];
  char systemName[256];
  char currentWorkingDir[1024];

  if (getUserName(userName, sizeof(userName))) {
    fprintf(stderr, "Unable to get username\n");
    return 1;
  }

  if (getSystemName(systemName, sizeof(systemName))) {
    fprintf(stderr, "Unable to get system name\n");
    return 1;
  }

  if (getCurrentWorkingDirectory(currentWorkingDir,
                                 sizeof(currentWorkingDir))) {
    fprintf(stderr, "Unable to get CWD\n");
    return 1;
  }

  char *input = NULL;
  size_t inputCapacity = 0;

  while (1) {

    if (getCurrentWorkingDirectory(currentWorkingDir,
                                   sizeof(currentWorkingDir))) {
      strcpy(currentWorkingDir, "?");
    }

    // Display shell prompt
    printf("%s@%s:%s> ", userName, systemName, currentWorkingDir);
    fflush(stdout);

    // Read user input dynamically
    ssize_t bytesRead = getline(&input, &inputCapacity, stdin);

    // Handle EOF (Ctrl+D) or input error
    if (bytesRead == -1) {
      printf("\n");
      break;
    }

    // Remove trailing newline
    input[strcspn(input, "\n")] = '\0';

    if (strlen(input) == 0) {
      continue;
    }

    Command cmd;

    if (!parseCommand(input, &cmd)) {
      fprintf(stderr, "Failed to tokenize the input\n");
      continue;
    }

    // No tokens: nothing to run.
    if (cmd.argc == 0) {
      freeCommand(&cmd);
      continue;
    }

    if (isBuiltin(cmd.argv[0])) {
      if (strcmp(cmd.argv[0], "cd") == 0) {

        if (cdHandler(&cmd)) {
          fprintf(stderr, "Could Not cd now !!\n");
        }

      } else if (strcmp(cmd.argv[0], "pwd") == 0) {

        if (pwdHandler(&cmd)) {
          fprintf(stderr, "Could Not pwd now !!\n");
        }

      } else if (strcmp(cmd.argv[0], "echo") == 0) {

        if (echoHandler(&cmd)) {
          fprintf(stderr, "could Not Echo\n");
        }

      } else if (strcmp(cmd.argv[0], "ls") == 0) {

        if (lsHandler(&cmd)) {
          fprintf(stderr, "Could Not execute ls\n");
        }

      } else if (strcmp(cmd.argv[0], "exit") == 0) {

        if (cmd.argc > 1) {
          fprintf(stderr, "exit: Too Many Arguments\n");
        } else {
          printf("Shutting Down XO\n");
          freeCommand(&cmd);
          break;
        }
      } else if (strcmp(cmd.argv[0], "search") == 0) {

        if (searchHandler(&cmd)) {
          fprintf(stderr, "search: could not search\n");
        }
      }
    } else {
      executeExternalCommand(&cmd);
    }

    // Debug: print parsed arguments
    // Remove this block when debugging is complete.
    /*
    for (size_t i = 0; i < cmd.argc; i++) {
        printf("argv[%zu] = %s\n", i, cmd.argv[i]);
    }
    */

    freeCommand(&cmd);
  }

  free(input);

  return 0;
}
