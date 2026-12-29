/*
 * Test the unistd directory functions for Elf/OS or ELF-DOS
 *
 *   dirtest2
 */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>


#define PATH_TEST_LEN 20

int Errors = 0;

char pathbuf[PATH_TEST_LEN + 1];
char *test_dir = "junk";



void fail(char *name) {
  printf("%s failed\n", name);
  Errors++;
}

void pr(char *s) {
  printf("%s\n", s);
}


void dir_test() {
  char *cur_dir = NULL;
  char *substr = NULL;
  int   result = 0;
  int   len = 0;

  printf("dir_1: get current directory\n");

  cur_dir = getcwd(NULL, 0);

  if (!cur_dir) {
    fail("dir_1");
  } else {
    printf("Path = %s\n", cur_dir);
  }

  /* save length for later test */
  len = strlen(cur_dir);
  /* free allocated buffer */
  free(cur_dir);
  cur_dir = NULL;


  printf("dir_2: create directory %s\n", test_dir);
  result = mkdir(test_dir);
  if (result) {
    fail("dir_2");
  }

  printf("dir_3: change directory %s\n", test_dir);
  result = chdir(test_dir);
  if (result) {
    fail("dir_3");
  }

  printf("dir_4: get current path\n");
  cur_dir = getcwd(NULL, 0);
  if (cur_dir) {
    printf("path = %s\n", cur_dir);
    substr = strstr(cur_dir, test_dir);
    /* cwd path should end with test dir */
    if (!substr) {
      fail("dir_4 (dir not found in path)");
    }
    /* free allocated memory */
    free(cur_dir);
    cur_dir = NULL;
  } else {
    fail("dir_4 (getcwd failed)");
  }

  printf("dir_5: change to parent directory\n");
  result = chdir("..");
  if (result) {
    fail("dir_5");
  }

  if (len < PATH_TEST_LEN) {
    printf("dir_6: get current directory into buffer\n");
    cur_dir = getcwd(pathbuf, PATH_TEST_LEN);
    if (cur_dir) {
      printf("Path = %s\n", pathbuf);
    } else {
      fail("dir_6");
    }
  } else {
    fail("dir_6 (path too long for buffer)");
  }

  printf("dir_7: remove the test directory %s\n", test_dir);
  result = rmdir(test_dir);
  if (result) {
    fail("dir_7");
  }

  /* negative test: directory should be gone */
    printf("dir_8: verify test directory is gone\n");
  result = chdir(test_dir);

  /* if we can change into the directory, it's still there */
  if (!result) {
    fail("dir_8");
  }
}

int main(int argc, char **argv) {

  dir_test();

  if (Errors) {
    printf("%d test(s) failed\n", Errors);
  } else {
    pr("all tests passed");
  }

  return Errors ? EXIT_FAILURE : EXIT_SUCCESS;
}
