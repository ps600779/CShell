#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

typedef struct {
  char **argv;
  size_t argc;
  size_t capacity;
  int is_background;
} Command;

int parseCommand(char *input, Command *cmd);

void freeCommand(Command *cmd);

#endif
