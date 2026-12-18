#pragma once

#include "shic/container/string.h"

bool cmd_runCapture(char *const *argv, int fd, String *buf);
bool cmd_run(char *const *argv);
