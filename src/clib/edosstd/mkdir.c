#define _ELFCLIB_
#include <stdlib.h>
#include <errno.h>
#include "edos.h"

#pragma             extrn Cerrno

int mkdir(char *path) {
  int result;

  /* if path is null or empty string */
  if (!path || (*path == '\0')) {
    /* set invalid argument error */
    errno = EINVAL;
    return EOF;
  }

  asm("         gosub s_lget16  ; get the path argument ");
  asm("           dw 0          ; get from the local variable");
  asm("         copy ra, rf     ; set buffer pointer to path string");
  _KSAVE
  asm("         call K_DIR_CREATE  ; attempt to find the file");
  _KRESTORE
  _KRESULT
  asm("         gosub s_lset16  ; set result argument ");
  asm("           dw -2         ; on argument stack");

  if (result) {
      /* bad path or already exists */
      errno = EACCES;
  }

  return result;
}
