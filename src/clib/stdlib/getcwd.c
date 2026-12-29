#define _ELFCLIB_
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

/* define only extern procedures required */
#pragma             extrn Cerrno
#pragma             extrn Cmalloc
#pragma             extrn Cfree
#pragma             extrn Cstrlen
#pragma .link .library string.lib


/*
 * Get the current working directory,
 * as a string in a buffer of length size.
 * If buffer is NULL, allocate space for
 * the path string for the caller to free.
 *
 * Returns: char * to path string
 *   NULL on error.
 */

char *getcwd(char *buf, size_t size) {
  char *tmp;
  int i;

  /* if buffer is given, we must have a vaild size */
  if (buf && !size) {
    /* set invalid argument error */
    errno = EINVAL;
    return NULL;
  }

  /* allocate temporary buffer as maximum size */
  tmp = malloc(PATH_MAX);

  if (!tmp) {
    errno = ENOMEM;
    /* if we have buffer, set it to empty */
    if (buf) {
      buf[0] = 0;
    }
    return NULL;
  }

  /* set tmp buffer as empty for API call */
  tmp[0] = 0;

  asm("         gosub s_lget16  ; get the tmp buffer ");
  asm("           dw -2         ; get from the local variable");
  asm("         copy ra, rf     ; set buffer pointer to path string");
  asm("         push r7         ; save ESP");
  asm("         push r9         ; save subroutine pointer");
  asm("         push rb         ; save stack frame base pointer");
  asm("         ldi     0       ; clear D for directory API call");
  asm("         call O_CHDIR    ; attempt to change directory");
  asm("         pop  rb         ; restore stack frame base pointer");
  asm("         pop  r9         ; restore subroutine pointer");
  asm("         pop  r7         ; restore ESP");


  /* if given a buffer, fill it with the path string */
  if (buf) {
    for(i = 0; i < size; i++) {
      buf[i] = tmp[i];
      /* if we copied a null we are done */
      if (buf[i] == 0) {
        break;
      }
    } // for


    /* free tmp buffer now that we are done */
    free(tmp);

    /* if directory string was too long for buffer, return error */
    if (i == size) {
      /* truncate string at end of buffer */
      buf[size - 1] = 0;
      errno = ENAMETOOLONG;
      return NULL;
    } // if i == size
  } // if buf

  /* return pointer to path string */
  return buf ? buf : tmp;
}
