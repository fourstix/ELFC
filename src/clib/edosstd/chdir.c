#define _ELFCLIB_
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include "edos.h"

#pragma             extrn Cerrno
#pragma             extrn Cmalloc
#pragma             extrn Cfree
#pragma             extrn Cstrlen
#pragma             extrn Cstrcpy
#pragma .link .library string.lib

int chdir(char *path) {
  int result;
  char *tmp;
  int len = path ? strlen(path) : 0;

  /* if path is null or empty string */
  if (!path || len == 0) {
    /* set invalid argument error */
    errno = EINVAL;
    return EOF;
  }

  /* does path end in separator ? */
  if (path[len-1] == '/') {
    tmp = malloc(len+1);
    strcpy(tmp, path);
  } else {
    tmp = malloc(len+2);
    strcpy(tmp, path);
    /* add slash at end of path */
    tmp[len] = '/';
    tmp[len+1] = 0;
  }

  asm("         gosub s_lget16  ; get the path argument ");
  asm("           dw -4          ; get from the tmp variable");
  asm("         copy ra, rf     ; set buffer pointer to path string");
  _KSAVE
  asm("         call    K_PATH_RESOLVE      ; RD = parent cluster, RF = final; component, RC.0 = resolved drive");
  asm("         lbnf    ok              ; bad intermediate component or unmounted drive");
  _KRESTORE
  asm("         lbr error");
  asm("ok:      glo     rc                  ; D = resolved drive, RD = parent cluster");
  asm("         call    K_SETCURDIR         ; D = drive, RD = cluster");
  _KRESTORE
  asm("         ldi  0          ; set zero value for success");
  asm("         lskp            ; skip over load error bytes");
  asm("error:   ldi  $ff        ; set -1 for error");
  asm("         phi  ra         ; set result");
  asm("         plo  ra         ; set result in ra ");
  asm("         gosub s_lset16  ; set result argument ");
  asm("           dw -2         ; on argument stack");


  if (result) {
      /* bad path or already exists */
      errno = EACCES;
  }

  /* free the temp variable */
  free(tmp);
  return result;
}
