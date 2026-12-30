#define _ELFCLIB_
#include <stdlib.h>
#include <string.h>
#include <errno.h>


/* define only extern procedures required */
#pragma             extrn Cerrno
#pragma             extrn Cfullpath
#pragma             extrn Cfree



int rmdir(char *path) {
  char *p;
  int result;

  /* if path is null or empty string */
  if (!path || (*path == '\0')) {
    /* set invalid argument error */
    errno = EINVAL;
    return EOF;
  }

  /* resolve any dots in path */
  p = fullpath(path);

  /* if NULL we ran out of memory */
  if(!p) {
    errno = ENOMEM;
    return EOF;
  }

  asm("         gosub s_lget16  ; get the path argument ");
  asm("           dw -2         ; get from the local variable");
  asm("         copy ra, rf     ; set buffer pointer to path string");
  asm("         push r7         ; save ESP");
  asm("         push r9         ; save subroutine pointer");
  asm("         push rb         ; save stack frame base pointer");
  asm("         ldi     0       ; clear D for directory API call");
  asm("         call O_RMDIR    ; attempt to remove directory");
  asm("         pop  rb         ; restore stack frame base pointer");
  asm("         pop  r9         ; restore subroutine pointer");
  asm("         pop  r7         ; restore ESP");
  asm("         ldi  0          ; set default value for success");
  asm("         lsnf            ; DF = 0, means success");
  asm("         ldi  $ff        ; otherwise set result for error");
  asm("         phi  ra         ; set result to 0 or -1 ");
  asm("         plo  ra         ; set result in ra ");
  asm("         gosub s_lset16  ; set result argument ");
  asm("           dw -4         ; on argument stack");

  if (result) {
      /* bad path or already exists */
      errno = EACCES;
  }

  /* free the allocated memory from fullpath */
  free(p);

  return result;
}
