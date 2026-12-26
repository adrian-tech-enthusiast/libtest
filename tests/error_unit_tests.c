/**
 * The tests make files with names of their own, and look at the numbers of open
 * files, which C11 doesn't have.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/test.h"
#include "error_unit_tests.h"
#include "open_files.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define KEEP "unit_test_keep_errors()"
#define TAKE "unit_test_take_errors()"

/**
 * A path in a folder that isn't there.
 */
#define PATH_WITHOUT_FOLDER "/tmp/no/such/folder/errors.txt"

/**
 * The room for a text, unless a test needs another one.
 */
#define TEXT_SIZE 64

/**
 * A file for the errors, and one in the place of the standard error of the program,
 * so that a test sees what goes to which of them.
 */
struct error_files {

  /**
   * The file for the errors of one call.
   *
   * @var char kept_path[32].
   */
  char kept_path[32];

  /**
   * The file that stands for the standard error of the program.
   *
   * @var char outer_path[32].
   */
  char outer_path[32];

  /**
   * The number that leads back to the real standard error.
   *
   * @var int real_errors.
   */
  int real_errors;
};

/**
 * Some room for the errors, and what has to stand in it.
 */
struct room_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The room.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * The text that "Error: x" gives there.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The rooms for the eight bytes of "Error: x".
 */
static const struct room_case room_cases[] = {
  {"room for all of it", 9, "Error: x"},
  {"one byte too little: the text is cut, and the length says so", 8, "Error: "},
  {"room for two letters", 3, "Er"},
  {"room for the zero byte only", 1, ""},
};

/**
 * Make the two files, and put one in the place of the standard error.
 *
 * @param struct error_files *files
 *   Receives them.
 *
 * @return int
 *   0 on success; 1 when a file can't be made.
 */
static int open_error_files(struct error_files *files) {
  *files = (struct error_files){"/tmp/libtest_XXXXXX", "/tmp/libtest_XXXXXX", -1};
  int kept_file = mkstemp(files->kept_path);
  if (kept_file == -1) {
    printf("[Failed] the file for the errors of a call can't be made.\n");
    return 1;
  }
  // What the file held before is lost.
  ssize_t written_length = write(kept_file, "of an earlier run", 17);
  close(kept_file);
  int outer_file = mkstemp(files->outer_path);
  if (outer_file == -1) {
    printf("[Failed] the file in the place of the standard error can't be made.\n");
    return 1;
  }
  files->real_errors = dup(STDERR_FILENO);
  if (files->real_errors == -1) {
    printf("[Failed] the way back for the standard error can't be made.\n");
    close(outer_file);
    remove(files->outer_path);
    remove(files->kept_path);
    return 1;
  }
  dup2(outer_file, STDERR_FILENO);
  close(outer_file);
  return unit_test_report(KEEP, (written_length == 17), "the file has a text of an earlier run");
}

/**
 * Bring the real standard error back, and compare what went to the file in its
 * place.
 *
 * @param const struct error_files *files
 *   The files, which are removed.
 * @param const char *expected
 *   What the program had to print, but for the call that is tested.
 * @param const char *name
 *   Which check it is.
 *
 * @return int
 *   0 when the text is right; otherwise 1.
 */
static int close_error_files(const struct error_files *files, const char *expected, const char *name) {
  fflush(stderr);
  dup2(files->real_errors, STDERR_FILENO);
  close(files->real_errors);
  FILE *stream = fopen(files->outer_path, "rb");
  size_t length = strlen(expected);
  int is_right = unit_test_stream_holds(stream, expected, length);
  if (stream != NULL) {
    fclose(stream);
  }
  remove(files->outer_path);
  remove(files->kept_path);
  return unit_test_report(TAKE, is_right, name);
}

/**
 * Tell whether a file is there.
 *
 * @param const char *path
 *   The file.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int file_exists(const char *path) {
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return 0;
  }
  fclose(stream);
  return 1;
}

/**
 * Check calls one after the other: one that prints, one that prints nothing, and one
 * with a zero byte.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_calls(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  int open_count = count_open_files();
  char text[TEXT_SIZE] = "not empty";
  fputs("before, ", stderr);
  int status = unit_test_keep_errors(files.kept_path);
  int failures = unit_test_report(KEEP, (status == 0), "the errors are kept");
  fputs("Error: no price.\n", stderr);
  long length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int text_order = strcmp(text, "Error: no price.\n");
  failures += unit_test_report(TAKE, (length == 17) && (text_order == 0), "the message of one call, letter by letter");
  int is_there = file_exists(files.kept_path);
  int next_count = count_open_files();
  failures += unit_test_report(TAKE, (is_there == 0) && (next_count == open_count), "the file is removed, and nothing stays open");

  fputs("between, ", stderr);
  unit_test_keep_errors(files.kept_path);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  failures += unit_test_report(TAKE, (length == 0) && (text[0] == '\0'), "a call that prints nothing");

  unit_test_keep_errors(files.kept_path);
  fputs("a", stderr);
  fputc('\0', stderr);
  fputs("\xFF", stderr);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int byte_order = memcmp(text, "a\0\xFF", 4);
  failures += unit_test_report(TAKE, (length == 3) && (byte_order == 0), "a zero byte inside, and the byte 0xFF");
  fputs("after.", stderr);
  failures += close_error_files(&files, "before, between, after.", "the standard error works again after each call");
  return failures;
}

/**
 * Check a text that is longer than its room.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_rooms(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  int failures = 0;
  for (size_t i = 0; i < sizeof(room_cases) / sizeof(room_cases[0]); i++) {
    const struct room_case *room = &room_cases[i];
    char text[TEXT_SIZE];
    memset(text, 'z', sizeof(text));
    unit_test_keep_errors(files.kept_path);
    fputs("Error: x", stderr);
    long length = unit_test_take_errors(files.kept_path, text, room->size);
    int text_order = strcmp(text, room->expected);
    int is_right = (length == 8) && (text_order == 0) && (text[room->size] == 'z');
    failures += unit_test_report(TAKE, is_right, room->name);
  }
  failures += close_error_files(&files, "", "nothing of a text that is cut comes later");
  return failures;
}

/**
 * Check a standard error with a buffer: what waits in it belongs to the call that
 * wrote it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_buffer(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  char buffer[BUFSIZ];
  setvbuf(stderr, buffer, _IOFBF, sizeof(buffer));
  char text[TEXT_SIZE];
  fputs("before, ", stderr);
  unit_test_keep_errors(files.kept_path);
  fputs("kept", stderr);
  long length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  fputs("after.", stderr);
  int text_order = strcmp(text, "kept");
  int failures = unit_test_report(TAKE, (length == 4) && (text_order == 0), "only the errors of the call, with a buffer");
  failures += close_error_files(&files, "before, after.", "what waited in the buffer goes to the standard error");
  // The buffer ends with this function.
  setvbuf(stderr, NULL, _IONBF, 0);
  return failures;
}

/**
 * Check a second start before the end, and an end without a start.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_order(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  char text[TEXT_SIZE] = "not empty";
  long length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int failures = unit_test_report(TAKE, (length == -1) && (text[0] == '\0'), "nothing is kept: -1, and an empty text");

  unit_test_keep_errors(files.kept_path);
  fputs("one ", stderr);
  int status = unit_test_keep_errors(files.outer_path);
  failures += unit_test_report(KEEP, (status == 1), "a second start is refused");
  fputs("two", stderr);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int text_order = strcmp(text, "one two");
  failures += unit_test_report(TAKE, (length == 7) && (text_order == 0), "the first start goes on after a second one");
  failures += close_error_files(&files, "", "a second start doesn't touch its file");
  return failures;
}

/**
 * Check what unit_test_keep_errors() refuses: nothing changes then.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_starts(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  int open_count = count_open_files();
  int status = unit_test_keep_errors(NULL);
  int failures = unit_test_report(KEEP, (status == 1), "no path");
  status = unit_test_keep_errors(PATH_WITHOUT_FOLDER);
  failures += unit_test_report(KEEP, (status == 1), "a path in a folder that isn't there");
  system_wrapper_fail(SYSTEM_CALL_FFLUSH);
  status = unit_test_keep_errors(files.kept_path);
  failures += unit_test_report(KEEP, (status == 1), "what waits in the buffer can't be written");
  system_wrapper_fail(SYSTEM_CALL_DUP);
  status = unit_test_keep_errors(files.kept_path);
  failures += unit_test_report(KEEP, (status == 1), "there is no way back");
  system_wrapper_fail(SYSTEM_CALL_DUP2);
  status = unit_test_keep_errors(files.kept_path);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  failures += unit_test_report(KEEP, (status == 1), "the file can't take the place of the standard error");
  int next_count = count_open_files();
  failures += unit_test_report(KEEP, (next_count == open_count), "nothing stays open after a refusal");
  char text[TEXT_SIZE];
  long length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  failures += unit_test_report(TAKE, (length == -1), "nothing is kept after a refusal");
  fputs("still here", stderr);
  failures += close_error_files(&files, "still here", "a refused start leaves the standard error alone");
  return failures;
}

/**
 * Check what unit_test_take_errors() refuses: the standard error is back all the same.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_ends(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  char text[TEXT_SIZE] = "not empty";
  unit_test_keep_errors(files.kept_path);
  long length = unit_test_take_errors(NULL, text, sizeof(text));
  int failures = unit_test_report(TAKE, (length == -1) && (text[0] == '\0'), "no path");
  int status = unit_test_keep_errors(files.kept_path);
  failures += unit_test_report(TAKE, (status == 0), "without a path, the standard error comes back too");
  length = unit_test_take_errors(files.kept_path, NULL, sizeof(text));
  int is_there = file_exists(files.kept_path);
  failures += unit_test_report(TAKE, (length == -1) && (is_there == 0), "no text, and the file is removed");
  text[0] = 'z';
  unit_test_keep_errors(files.kept_path);
  length = unit_test_take_errors(files.kept_path, text, 0);
  failures += unit_test_report(TAKE, (length == -1) && (text[0] == 'z'), "no room at all");

  unit_test_keep_errors(files.kept_path);
  remove(files.kept_path);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  failures += unit_test_report(TAKE, (length == -1) && (text[0] == '\0'), "a file that is gone");
  fputs("back", stderr);
  failures += close_error_files(&files, "back", "the standard error is back after a -1");
  return failures;
}

/**
 * Check files that can be opened and not read: one fails at once, and one in the
 * middle.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_unreadable_files(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  // A folder can be opened, and fails only when it is read.
  int open_count = count_open_files();
  char text[TEXT_SIZE] = "not empty";
  unit_test_keep_errors(files.kept_path);
  remove(files.kept_path);
  int folder_status = mkdir(files.kept_path, S_IRWXU);
  long length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int failures = unit_test_report(TAKE, (folder_status == 0) && (length == -1) && (text[0] == '\0'), "a file that can't be read");

  int writing_end = -1;
  FILE *unfinished = unit_test_open_unfinished_pipe("half", 4, &writing_end);
  unit_test_keep_errors(files.kept_path);
  system_wrapper_give(unfinished);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  failures += unit_test_report(TAKE, (unfinished != NULL) && (length == -1) && (text[0] == '\0'), "a file that fails in the middle leaves no text");
  close(writing_end);
  int next_count = count_open_files();
  failures += unit_test_report(TAKE, (next_count == open_count), "nothing stays open after a file that can't be read");
  failures += close_error_files(&files, "", "nothing of it reaches the standard error");
  return failures;
}

/**
 * Check a full disk, and a standard error that can't come back at once.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_system_failures(void) {
  struct error_files files;
  if (open_error_files(&files) != 0) {
    return 1;
  }
  // A link, because the file is removed in the end.
  remove(files.kept_path);
  int link_status = symlink("/dev/full", files.kept_path);
  int status = unit_test_keep_errors(files.kept_path);
  fputs("no room", stderr);
  char text[TEXT_SIZE] = "not empty";
  long length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int failures = unit_test_report(KEEP, (link_status == 0) && (status == 0), "a full disk can be opened");
  int has_error = ferror(stderr);
  failures += unit_test_report(TAKE, (length == -1) && (text[0] == '\0') && (has_error == 0), "a full disk is told, and forgotten");

  // Nothing can be read from the standard error, so this leaves a failure in it.
  int character = fgetc(stderr);
  unit_test_keep_errors(files.kept_path);
  fputs("Error: x", stderr);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  failures += unit_test_report(TAKE, (character == EOF) && (length == 8), "a failure before the call doesn't count");

  unit_test_keep_errors(files.kept_path);
  system_wrapper_fail(SYSTEM_CALL_FFLUSH);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  system_wrapper_fail(SYSTEM_CALL_NONE);
  failures += unit_test_report(TAKE, (length == -1) && (text[0] == '\0'), "a text that is still in the buffer can't be written");

  unit_test_keep_errors(files.kept_path);
  fputs("kept", stderr);
  system_wrapper_fail(SYSTEM_CALL_DUP2);
  length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  system_wrapper_fail(SYSTEM_CALL_NONE);
  long next_length = unit_test_take_errors(files.kept_path, text, sizeof(text));
  int text_order = strcmp(text, "kept");
  failures += unit_test_report(TAKE, (length == -1) && (next_length == 4) && (text_order == 0), "the errors are still kept when the standard error can't come back");
  failures += close_error_files(&files, "", "nothing of it reaches the standard error");
  return failures;
}

/**
 * Check that a failed dup() leaves the standard error alone.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_dup_failure(void) {
  struct error_files files;
  system_wrapper_fail(SYSTEM_CALL_DUP);
  int status = open_error_files(&files);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  int kept_is_there = file_exists(files.kept_path);
  int outer_is_there = file_exists(files.outer_path);
  return unit_test_report(KEEP, (status != 0) && (kept_is_there == 0) && (outer_is_there == 0), "no way back for the standard error: nothing is made");
}

/** {@inheritdoc} */
int run_error_unit_tests(void) {
  int failures = check_calls();
  failures += check_rooms();
  failures += check_buffer();
  failures += check_order();
  failures += check_refused_starts();
  failures += check_refused_ends();
  failures += check_unreadable_files();
  failures += check_system_failures();
  failures += check_dup_failure();
  if (failures > 0) {
    printf("%d checks of the errors failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
