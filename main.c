#define _PROGRAM_NAME "whoami"

#include <errno.h>
#include <pwd.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "builtins.h"
#include "ls.h"
#include "parser.h"
#include "utils.h"

int isBuiltin(const char *command) {
  const char *builtins[] = {"cd", "pwd", "ls", "echo", "pinfo"};

  size_t count = sizeof(builtins) / sizeof(builtins[0]);

  for (size_t i = 0; i < count; i++) {
    if (strcmp(command, builtins[i]) == 0) {
      return 1;
    }
  }

  return 0;
}

void executeExternal(Command *cmd) {
  pid_t pid = fork();

  if (pid < 0) {
    perror("fork");
    return;
  }

  // Child process
  if (pid == 0) {

    execvp(cmd->argv[0], cmd->argv);

    perror(cmd->argv[0]);
    _exit(127);

  } else {
    // my shell

    if (cmd->is_background) {
      printf("%d\n", pid);
      fflush(stdout);

    } else {
      int status;

      while (waitpid(pid, &status, 0) == -1) {
        if (errno == EINTR) {
          continue;
        }

        perror("waitpid");
        break;
      }
    }
  }
}

void reapBackgroundProcesses(void) {
  int status;
  pid_t pid;

  while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
    // children processes reaped ......
  }

  if (pid == -1 && errno != ECHILD && errno != EINTR) {
    perror("waitpid");
  }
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

    // Clean up completed background processes.
    reapBackgroundProcesses();

    if (getCurrentWorkingDirectory(currentWorkingDir,
                                   sizeof(currentWorkingDir))) {
      strcpy(currentWorkingDir, "?");
    }

    printf("%s@%s:%s> ", userName, systemName, currentWorkingDir);

    fflush(stdout);

    ssize_t bytesRead = getline(&input, &inputCapacity, stdin);

    if (bytesRead == -1) {
      printf("\n");
      break;
    }

    input[strcspn(input, "\n")] = '\0';

    if (strlen(input) == 0) {
      continue;
    }

    Command cmd;

    if (!parseCommand(input, &cmd)) {
      fprintf(stderr, "Failed to tokenize the input\n");
      continue;
    }

    if (cmd.argc == 0) {
      freeCommand(&cmd);
      continue;
    }

    // exit command
    if (strcmp(cmd.argv[0], "exit") == 0) {

      if (cmd.argc > 1) {
        fprintf(stderr, "exit: Too Many Arguments\n");
      } else {
        printf("Shutting Down XO\n");
        freeCommand(&cmd);
        break;
      }

    }

    // Internal commands.
    else if (isBuiltin(cmd.argv[0])) {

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
          fprintf(stderr, "Could Not Echo\n");
        }

      } else if (strcmp(cmd.argv[0], "ls") == 0) {

        if (lsHandler(&cmd)) {
          fprintf(stderr, "Could Not execute ls\n");
        }
      }
    }

    /*
     * External commands.
     */
    else {
      executeExternal(&cmd);
    }

    freeCommand(&cmd);
  }

  free(input);

  return 0;
}
