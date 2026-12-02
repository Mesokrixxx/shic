#pragma once

#include "shic/types/any.h"
#include "shic/io/color.h"

#define log(fmt, ...) _logStepImpl(1, IO_COLBLU "LOG" IO_COLRST, fmt __VA_OPT__(,) __VA_ARGS__)
#define warn(fmt, ...) _logStepImpl(1, IO_COLYEL "WRN" IO_COLRST, fmt __VA_OPT__(,) __VA_ARGS__)
#define error(fmt, ...) _logStepImpl(2, IO_COLRED "ERR" IO_COLRST, fmt __VA_OPT__(,) __VA_ARGS__)

// ---

#define _logStepImpl(fd, header, fmt, ...) \
	_logImpl(fd, __FILE__, __LINE__, __func__, header, fmt, (Any[]){ any(__VA_ARGS__) }, NARG(__VA_ARGS__))

void _logImpl(int fd, const char *file, int line, const char *func, const char *header, const char *fmt, const Any *args, u64 argCount);
