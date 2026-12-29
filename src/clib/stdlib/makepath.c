#define _ELFCLIB_
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

/* define only extern procedures required */
#pragma             extrn Cerrno
#pragma             extrn Cstrlen
#pragma             extrn Cmemmove
#pragma             extrn Cstrcpy
#pragma             extrn Cgetcwd
#pragma .link .library string.lib


/*
 * Allocate a buffer and fill it with the pathname
 * created from the path name relative to the current
 * working directory
 */
char* makepath(char* path) {
  char* cwd;
	int bufferlen;
	int rplen;
	int cwdlen;
  char c;
  int i, ii, p;
  int delen;
  char *rpath;

  /* check path for invalid values, NULL or empty string  */
  if (!path || (*path == '\0')) {
    errno = EINVAL;
    return NULL;
  }

  /*
   * check path  drive information and skip over drive info
   *  //n gives the drive number in Mini-DOS
   */
  if (path[0] == '/' && path[1] == '/'  && path[2] != '\0') {
    /* Mini-DOS drive //n + path */
    rpath = path + 3;
  } else {
    rpath = path;
  }


  /* get current working directory from system */
  cwd = getcwd(NULL, 0);

  /* check cwd for NULL error */
  if (!cwd) {
    /* errno was set by call to getcwd */
    return NULL;
  }

  cwdlen = strlen(cwd);

  /* remove any drive information "//n" at the beginning */
  if (cwd[0] == '/' && cwd[1] == '/'  && cwd[2] != '\0')  {
    memmove(cwd, cwd+3, cwdlen-2);
    cwdlen -= 3;
  }

	rplen = strlen(rpath);
  /* get length of buffer */
	bufferlen = cwdlen + rplen + 1;

  /* is the total length too big for the buffer? */
  if (bufferlen > PATH_MAX-1) {
    errno = EINVAL;
    return NULL;
  }

	if (rpath[0] != '/') {
		/* combine cwd with relative path */
		bufferlen += 1;

		if (cwd[1] == '\0') {
      /* root cwd */
			cwd[0] = '/';
			strcpy(cwd+1, rpath);
		} else {
			cwd[cwdlen] = '/';
			strcpy(cwd+(cwdlen+1), rpath);
    }
	} else {
    /* treat rpath as absolute path */
    strcpy(cwd, rpath);
    bufferlen = rplen + 1;
	}

	/* look for '.' and '/' chars and manipulate */
	for (i = 0; i < bufferlen; i++) {
		/* remove duplicate '/' except leading "//" */
		if (cwd[i] == '/' && cwd[i+1] == '/' && i > 0) {
			bufferlen -= 1;
			for (ii = i+1; ii <= bufferlen; ii++){
				cwd[ii] = cwd[ii+1];
			}
			i--;
			continue;
		}

		if (cwd[i] == '/') {
			i++;
			/* resolve ".." directories */
			if (cwd[i] == '.') {

				if (cwd[i+1] == '.' && ((c=cwd[i+2]) == '/' || c == '\0')) {
					/* ii must start at the previous directory */
					p = i-2; // char before the last '/'
          /* don't go beyond beginning */
          if (p < 0) p = 0;

					for (; cwd[p] != '/'; p--) {
            /* don't go before beginning of path string */
            if (p == 0) break;
          }
					delen = 3 + (i - p - 1);
					bufferlen -= delen;
					ii = p;
					for (; ii <= bufferlen; ii++){
						cwd[ii] = cwd[ii + delen];
            /* No need to move characters after null */
            if (cwd[ii] == '\0') {
              break;
            }
					}
					i -= delen-1;
					continue;
				}

				/* resolve "." directories */
				if ((c=cwd[i+1]) == '/' || c == '\0') {
					delen = 2;
					bufferlen -= delen;
					for (ii = i-1; ii <= bufferlen; ii++){
						cwd[ii] = cwd[ii + delen];
            /* No need to move characters after null */
            if (cwd[ii] == '\0') {
              break;
            }
					}
					//i -= delen-1;
          i -= delen;
					continue;
				}
			}
		}
	}

	if (bufferlen == 0 || cwd[0] == '\0') {
    /* if entire string disappears, set to root */
		cwd[0] = '/'; cwd[1] = '\0';
		bufferlen = 1;
	}	else if (cwd[bufferlen-1] == '/' ){
    /* remove trailing slash */
		cwd[bufferlen-1] = '\0';
	}

	return cwd;
}
