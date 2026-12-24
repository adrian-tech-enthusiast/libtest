/**
 * The file has a name of its own in each run, and mkstemp() of POSIX makes it.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * Print a number that a function gave.
 *
 * @param const char *name
 *   What it is about.
 * @param long number
 *   The number.
 */
static void show(const char *name, long number) {
  printf("%s: %ld\n", name, number);
}

/**
 * Find the number that the next open file would get. It is the same again when
 * everything that was opened since is closed.
 *
 * @return int
 *   The number.
 */
static int find_next_descriptor(void) {
  int descriptor = dup(STDOUT_FILENO);
  close(descriptor);
  return descriptor;
}

/**
 * Send the standard error to a file, and count what goes there. The output is
 * compared with expected/capture.txt.
 *
 * @return int
 *   EXIT_SUCCESS; EXIT_FAILURE when there is no file for it.
 */
int main(void) {
  char path[] = "/tmp/libtest_XXXXXX";
  int descriptor = mkstemp(path);
  if (descriptor == -1) {
    printf("A temporary file can't be made.\n");
    return EXIT_FAILURE;
  }
  // What the file held before doesn't count.
  ssize_t written_length = write(descriptor, "before", 6);
  close(descriptor);
  show("written before", (long)written_length);

  int status = unit_test_capture_errors(NULL);
  show("capture without a path", status);
  status = unit_test_capture_errors(path);
  show("capture", status);
  int descriptor_before = find_next_descriptor();
  long count = unit_test_count_captured(path);
  show("nothing printed", count);
  int descriptor_after = find_next_descriptor();
  show("files left open", descriptor_after - descriptor_before);
  fprintf(stderr, "abc");
  count = unit_test_count_captured(path);
  show("three bytes printed", count);
  fputc('\0', stderr);
  fputs("\xFF\n", stderr);
  count = unit_test_count_captured(path);
  show("three more, with a zero byte and 0xFF", count);

  count = unit_test_count_captured(NULL);
  show("count without a path", count);
  count = unit_test_count_captured("/tmp");
  show("count in a folder", count);
  remove(path);
  count = unit_test_count_captured(path);
  show("count in a file that is gone", count);

  // A standard error that is closed has no way back. The file doesn't take its place.
  close(STDERR_FILENO);
  status = unit_test_keep_errors(path);
  show("keep without a standard error", status);
  count = unit_test_count_captured(path);
  show("the file was not made", count);
  // This closes the stream too, so it comes last.
  status = unit_test_capture_errors("/tmp/no/such/folder/errors.txt");
  show("capture in a folder that isn't there", status);
  return EXIT_SUCCESS;
}
