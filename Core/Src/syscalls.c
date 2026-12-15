/*
 * syscalls.c - minimal newlib system-call stubs (as in STM32CubeIDE
 * projects). The firmware does not use files or stdio; these only satisfy
 * the C library at link time. _write sends to the serial log so printf()
 * would work if you ever add it.
 */
#include <errno.h>
#include <sys/stat.h>
#include "board.h"

int _write(int fd, char *ptr, int len)
{
    (void)fd;
    char buf[2] = { 0, 0 };
    for (int i = 0; i < len; i++) { buf[0] = ptr[i]; log_str(buf); }
    return len;
}

int _read(int fd, char *ptr, int len)   { (void)fd; (void)ptr; (void)len; errno = ENOSYS; return -1; }
int _close(int fd)                      { (void)fd; return -1; }
int _lseek(int fd, int ptr, int dir)    { (void)fd; (void)ptr; (void)dir; return 0; }
int _fstat(int fd, struct stat *st)     { (void)fd; st->st_mode = S_IFCHR; return 0; }
int _isatty(int fd)                     { (void)fd; return 1; }
