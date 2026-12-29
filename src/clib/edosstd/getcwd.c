#define _ELFCLIB_
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include "edos.h"

#pragma             extrn Cerrno
#pragma             extrn Cmalloc
#pragma             extrn Cfree
#pragma             extrn Cstrlen
#pragma             extrn Cmemmove

#pragma .link .library string.lib

#pragma PATH_BUF_LEN:    equ   128
#pragma PS_MAX_DEPTH:   equ     16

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
  int  i;
  char *tmp;
  char *pstr;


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
  } //if !tmp

  /* set tmp buffer to empty */
  tmp[0] = 0;

  _KSAVE
  asm("         gosub s_lget16 ; get the tmp buffer ");
  asm("           dw -4        ; in the local variable");
  asm("         load    rf, path_buf");
  asm("         ghi     ra");
  asm("         str     rf");
  asm("         inc     rf");
  asm("         glo     ra");
  asm("         str     rf     ; path buffer points to tmp memory");

  asm("         ldi     $ff                 ; get cur directory on current drive");
  asm("         call    K_GETCURDIR         ; D = cur_drive (0-3) RD = current cluster");
  asm("         plo     r9                  ; save cur_drive");
  asm("         load    rf, drive");
  asm("         glo     r9");
  asm("         str     rf                  ; save in drive");

  asm("         load    rf, clust           ; save cluster");
  asm("         ghi     rd");
  asm("         str     rf");
  asm("         inc     rf");
  asm("         glo     rd");
  asm("         str     rf                  ; clust = current cluster");


  asm("         ghi     rd                  ; are we already at root?");
  asm("         lbnz    ps_walk             ; if not walk path");
  asm("         glo     rd");
  asm("         lbnz    ps_walk");

  asm("         load    rf, path_buf        ; get buffer address");
  asm("         lda     rf                  ; get hi byte");
  asm("         phi     rd");
  asm("         ldn     rf                  ; get lo byte");
  asm("         plo     rd");
  asm("         inc     rd");
  asm("         inc     rd");
  asm("         inc     rd                  ; rd = path_buf + 3, copy string in backwards ");

  asm("         ldi     0");
  asm("         str     rd");
  asm("         dec     rd");
  asm("         ldi     '/'");
  asm("         str     rd");
  asm("         lbr drv_ltr                ; add drive letter and colon");

  asm("ps_walk:");
  asm("         load    rb, path_buf");
  asm("         lda     rb                  ; get hi byte");
  asm("         phi     rf");
  asm("         ldn     rb                  ; get lo byte");
  asm("         plo     rf");
  asm("         load    rb, PATH_BUF_LEN");
  asm("         addr16  rf, rb");
  asm("         ldi     0");
  asm("         str     rf");
  asm("         load    rb, cursor");
  asm("         ghi     rf");
  asm("         str     rb");
  asm("         inc     rb");
  asm("         glo     rf");
  asm("         str     rb                  ; cursor = pointer to the null");

  asm("         load    rf, depth_left");
  asm("         ldi     PS_MAX_DEPTH");
  asm("         str     rf");

  asm("ps_loop:");
  asm("         load    rf, depth_left");
  asm("         ldn     rf");
  asm("         lbz     ps_err");
  asm("         smi     1");
  asm("         str     rf                  ; depth_left -= 1");


  asm("         load    rf, clust           ; --- open clust, find its '..' entry -> parent cluster");
  asm("         lda     rf");
  asm("         phi     rd");
  asm("         ldn     rf");
  asm("         plo     rd                  ; RD = clust");
  asm("         call    K_DIR_OPEN");

  asm("ps_find_dotdot:");
  asm("         load    rf, ps_dir_result");
  asm("         call    K_DIR_READ");
  asm("         lbdf    ps_err              ; ran out of entries: shouldn't happen for a real subdirectory");
  asm("         load    rf, ps_dir_result   ; RF = entry name");
  asm("         lda     rf");
  asm("         smi     '.'                 ; check for string '.','.',0");
  asm("         lbnz    ps_find_dotdot");
  asm("         lda     rf");
  asm("         smi     '.'");
  asm("         lbnz    ps_find_dotdot");
  asm("         ldn     rf");
  asm("         lbnz    ps_find_dotdot");

  asm("         load    rf, ps_dir_result                 ; parent = this entry's DIRENT_CLUST");
  asm("         load    rd, DIRENT_CLUST");
  asm("         addr16  rf, rd");
  asm("         lda     rf                  ; D = cluster high byte");
  asm("         phi     rd");
  asm("         ldn     rf                  ; D = cluster low byte");
  asm("         plo     rd");
  asm("         load    rf, parent");
  asm("         ghi     rd");
  asm("         str     rf");
  asm("         inc     rf");
  asm("         glo     rd");
  asm("         str     rf                  ; parent = RD");

  asm("         call    K_DIR_OPEN            ; --- open parent in RD, find the entry whose cluster == clust");

  asm("ps_find_self:");
  asm("         load    rf, ps_dir_result");
  asm("         call    K_DIR_READ");
  asm("         lbdf    ps_err              ; ran out: shouldn't happen");

  asm("         load    rf, ps_dir_result");
  asm("         load    rb, DIRENT_CLUST");
  asm("         addr16  rf, rb");
  asm("         lda     rf                  ; D = entry cluster high byte, RF -> entry cluster low byte");
  asm("         str     r2                  ; Save in M(X) for comparison");
  asm("         load    rb, clust");
  asm("         ldn     rb                  ; D = clust high byte");
  asm("         sm                          ; D = clust.hi - entry.hi");
  asm("         lbnz    ps_find_self        ; mismatch: keep looking");

  asm("         ldn     rf                  ; D = entry cluster low byte");
  asm("         str     r2                  ; Save in M(X) for comparison");
  asm("         inc     rb                  ; RB -> clust low byte");
  asm("         ldn     rb                  ; D = clust low byte");
  asm("         sm                          ; D = clust.lo - entry.lo");
  asm("         lbnz    ps_find_self        ; mismatch: keep looking");

  asm("         load    ra, ps_dir_result     ; match: ps_dir_result's name is this level's path");
  asm("         copy    ra, rf                ; RA = name start");

  asm("ps_namelen:       ; --- prepend '/' + name to path_buf ---");
  asm("         ldn     rf");
  asm("         lbz     ps_namelen_done");
  asm("         inc     rf");
  asm("         lbr     ps_namelen");
  asm("ps_namelen_done:");

  asm("         copy    rf, rc              ; RF = pointer to the name's null terminator");
  asm("         subr16  rc, ra              ; RC = namelen");

  asm("         load    rf, cursor");
  asm("         lda     rf");
  asm("         phi     rd");
  asm("         ldn     rf");
  asm("         plo     rd                  ; RD = cursor");
  asm("         subr16  rd, rc              ; RD = cursor - namelen (name dest)");
  asm("         copy    rd, rb              ; RB = copy destination");
  asm("         clc                         ; clear DF from arithmetic");
  asm("ps_copy_name:");
  asm("         glo     rc");
  asm("         lbz     ps_copy_done");
  asm("         lda     ra                  ; D = source char, RA++");
  asm("         str     rb");
  asm("         inc     rb");
  asm("         dec     rc");
  asm("         lbr     ps_copy_name");
  asm("ps_copy_done:");
  asm("         dec     rd                  ; make room for the separator");
  asm("         ldi     '/'");
  asm("         str     rd");

  asm("         load    rf, cursor");
  asm("         ghi     rd");
  asm("         str     rf");
  asm("         inc     rf");
  asm("         glo     rd");
  asm("         str     rf                  ; cursor = RD (new position)");


  asm("         load    rf, parent                        ; --- move up one level: clust = parent ---");
  asm("         lda     rf");
  asm("         phi     rd");
  asm("         ldn     rf");
  asm("         plo     rd");
  asm("         load    rf, clust");
  asm("         ghi     rd");
  asm("         str     rf");
  asm("         inc     rf");
  asm("         glo     rd");
  asm("         str     rf                  ; clust = parent");

  asm("         ghi     rd                  ; if we just reached root, we're done");
  asm("         lbnz    ps_loop             ; otherwise walk up another level (RD still = parent)");
  asm("         glo     rd");
  asm("         lbnz    ps_loop");

  asm("         load    rf, cursor");
  asm("         lda     rf");
  asm("         phi     rd");
  asm("         ldn     rf");
  asm("         plo     rd");

  asm("drv_ltr: dec     rd");
  asm("         ldi     ':'");
  asm("         str     rd");
  asm("         dec     rd");
  asm("         load    rf, drive");
  asm("         ldn     rf");

  asm("         plo     r9                  ; R9.0 = slot (plo leaves D alone)");
  asm("         smi     DRIVE_COUNT");
  asm("         lbdf    dlo_bad             ; slot >= DRIVE_COUNT");

  asm("         load    rf, DRIVE_DATA_PTR");
  asm("         lda     rf");
  asm("         phi     r8");
  asm("         ldn     rf");
  asm("         plo     r8                  ; R8 = drive_present's address");
  asm("         copy    r8, rf");
  asm("         load    r8, DRIVE_LETTER_OFF");
  asm("         addr16  rf, r8              ; RF = &drive_letter[0]");
  asm("         glo     r9");
  asm("         plo     r8");
  asm("         ldi     0");
  asm("         phi     r8                  ; R8 = slot, zero-extended");
  asm("         addr16  rf, r8              ; RF = &drive_letter[slot]");

  asm("         ldn     rf");
  asm("         clc                         ; clear DF after arithmetic");

  asm("str_drv: str     rd                  ; store drive letter at start of path");
  asm("         load    rf, cursor");
  asm("         ghi     rd");
  asm("         str     rf");
  asm("         inc     rf");
  asm("         glo     rd");
  asm("         str     rf                  ; cursor = RD (new position)");
  asm("         clc");
  asm("         lbr ps_done                 ; jump over data objects");
  asm("dlo_bad: ldi     '?'                 ; put invalid drive letter in string");
  asm("         lbr     str_drv");

  asm("ps_err:  stc");
  asm("ps_done:");
  _KRESTORE
  _KRESULT
  asm("         gosub s_lset16 ; set the result value ");
  asm("           dw -2        ; in the local variable");
  asm("         load    rf, cursor");
  asm("         lda     rf");
  asm("         phi     ra");
  asm("         ldn     rf");
  asm("         plo     ra");
  asm("         gosub s_lset16  ; set the path str buffer ");
  asm("           dw -6         ; in the local variable");

  /*  kernel error accessing path */
  if (EOF == i) {
    if (tmp) {
      free(tmp);
    }
    if (buf) {
      buf[0] = 0;
    }
    errno = EACCES;
    return NULL;
  }

  /* if given a buffer, fill it with the path string */
  if (buf) {
    for(i = 0; i < size; i++) {
      buf[i] = pstr[i];
      /* if we copied a null we are done */
      if (buf[i] == 0) {
        break;
      }
    } // for


    /* free tmp buffer now that we are done */
    free(tmp);

    /* if directory string was too long for buffer, return error */
    if (i >= size) {
      /* truncate string at end of buffer */
      buf[size - 1] = 0;
      errno = ENAMETOOLONG;
      return NULL;
    } // if i == size
  } else {
    /* move path string to front of tmp buffer */
    if (pstr != tmp) {
      memmove(tmp, pstr, strlen(pstr) + 1);
    }
  } // if buf

  /* return pointer to path string */
  return buf ? buf : tmp;

  asm(";------ static data for kernel API routines");
  asm("clust:      dw      0");
  asm("parent:     dw      0");
  asm("cursor:     dw      0");
  asm("path_buf:   dw      0");
  asm("depth_left: db      0");
  asm("drive:      db      0                   ; K_GETCURDIR's D return");
  asm("ps_dir_result: ds   DIRENT_LEN          ; 135-byte result buffer for K_DIR_READ");
}
