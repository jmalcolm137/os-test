#if __has_include(<sys/ioctl.h>)
#include <sys/ioctl.h>
#endif
#include <sys/wait.h>

#include <errno.h>
#if __has_include(<pty.h>)
#include <pty.h>
#endif
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#if __has_include(<util.h>)
#include <util.h>
#endif

#ifdef __minix__
#undef WNOWAIT
#define getpgid(pid) (!(pid) ? getpgrp() : (errno = ENOSYS, -1))
#endif

#include "../misc/errors.h"
