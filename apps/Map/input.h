#ifndef INPUT_H
#define INPUT_H

#include "tdlib.h"

typedef enum {
    INPUT_NONE,
    INPUT_MOVE,
    INPUT_CMD,
    INPUT_CMDLINE,
    INPUT_PAINT,
} InputKind;

typedef enum {
    QUIT,
} InputCmd;

typedef struct {
    InputKind kind;
    union {
        MoveCmd move;
    } value;
} Input;

Input parse_input(char c);

#endif