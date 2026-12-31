/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file error_unit_tests.c
 * @brief The tests of keeping what one call writes to the standard error.
 */

/**
 * The tests look into folders and at the numbers of open files, which C11 doesn't have.
 */
#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "error_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define KEEP "unit_test_keep_errors()"
#define TAKE "unit_test_take_errors()"

/**
 * The folder for the errors of a call. It is there during one test, and has to be empty
 * at its end.
 */
#define KEPT_FOLDER "kept"

/**
 * The file that stands for the standard error of the program during one test.
 */
#define OUTER_PATH "outer.txt"

/**
 * The room for a text, unless a test needs another one.
 */
#define TEXT_SIZE 64

/**
 * The room for the path of a file: the folder, and the longest name of Linux.
 */
#define PATH_SIZE 300

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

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
 * A start that is refused.
 */
struct refused_start_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The folder for the errors.
   *
   * @var const char *folder.
   */
  const char *folder;

  /**
   * The function of the system that fails.
   *
   * @var enum system_call call.
   */
  enum system_call call;
};

/**
 * The starts that are refused.
 */
static const struct refused_start_case refused_start_cases[] = {
  {"no folder", NULL, SYSTEM_CALL_NONE},
  {"a folder that isn't there", "no-such-folder", SYSTEM_CALL_NONE},
  {"what waits in the buffer can't be written", KEPT_FOLDER, SYSTEM_CALL_FFLUSH},
  {"there is no way back", KEPT_FOLDER, SYSTEM_CALL_FCNTL},
  {"the file can't take the place of the standard error", KEPT_FOLDER, SYSTEM_CALL_DUP2},
};

/**
 * Put an open file in the place of the standard error, and close its own number.
 *
 * @param int descriptor
 *   The file. With -1, nothing changes, and the checks of the test fail.
 */
static void replace_errors(int descriptor) {
  if (descriptor == -1) {
    return;
  }
  int error_number = fileno(stderr);
  dup2(descriptor, error_number);
  close(descriptor);
}

/**
 * Make the folder for the errors, and put a file in the place of the standard error, so
 * that a test sees what goes to which of them.
 *
 * @return int
 *   The number that leads back to the real standard error.
 */
static int start_test(void) {
  mkdir(KEPT_FOLDER, S_IRWXU);
  int error_number = fileno(stderr);
  int real_errors = dup(error_number);
  int outer_file = open(OUTER_PATH, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
  replace_errors(outer_file);
  return real_errors;
}

/**
 * Bring the real standard error back, and compare what went to the file in its place.
 *
 * @param int real_errors
 *   The number that leads back.
 * @param const char *expected
 *   What the program had to print, but for the call that is tested.
 * @param const char *name
 *   Which check it is.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t end_test(int real_errors, const char *expected, const char *name) {
  fflush(stderr);
  replace_errors(real_errors);
  size_t length = strlen(expected);
  bool is_right = unit_test_has_file_bytes(OUTER_PATH, expected, length);
  remove(OUTER_PATH);
  size_t failure_count = unit_test_report(TAKE, is_right, name);

  // Only an empty folder can be removed.
  int status = rmdir(KEPT_FOLDER);
  char folder_name[NAME_SIZE];
  (void)snprintf(folder_name, sizeof(folder_name), "%s: no file is left in the folder", name); // Each name fits.
  return failure_count + unit_test_report(TAKE, status == 0, folder_name);
}

/**
 * Find a file in the folder for the errors.
 *
 * @param char *path
 *   Receives its path: PATH_SIZE bytes; an empty text when there is none.
 *
 * @return size_t
 *   How many files there are. With several, the path is the one of the last.
 */
static size_t find_kept_file(char *path) {
  path[0] = '\0';
  DIR *folder = opendir(KEPT_FOLDER);
  if (folder == NULL) {
    return 0;
  }
  size_t count = 0;
  for (const struct dirent *entry = readdir(folder); entry != NULL; entry = readdir(folder)) {
    if (entry->d_name[0] != '.') {
      snprintf(path, PATH_SIZE, KEPT_FOLDER "/%s", entry->d_name);
      count++;
    }
  }
  closedir(folder);
  return count;
}

/**
 * Remove the file for the errors, as somebody else could.
 *
 * @param char *path
 *   Receives its path: PATH_SIZE bytes.
 *
 * @return size_t
 *   0 on success; 1 when there isn't one file, or it can't be removed.
 */
static size_t remove_kept_file(char *path) {
  size_t file_count = find_kept_file(path);
  int status = remove(path);
  return (file_count == 1 && status == 0) ? 0 : 1;
}

/**
 * Keep the errors of a call that prints a text, and take them.
 *
 * @param const char *printed
 *   What the call prints.
 * @param char *text
 *   Receives what was kept.
 * @param size_t size
 *   Its room.
 *
 * @return long
 *   What unit_test_take_errors() gave; -1 when the errors can't be kept.
 */
static long keep_text(const char *printed, char *text, size_t size) {
  if (unit_test_keep_errors(KEPT_FOLDER) != 0) {
    return -1;
  }
  fputs(printed, stderr);
  return unit_test_take_errors(text, size);
}

/**
 * Check two calls, one after the other: one that prints, and one that prints nothing.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_two_calls(void) {
  int real_errors = start_test();
  char text[TEXT_SIZE] = "not empty";
  fputs("before, ", stderr);
  long length = keep_text("Error: no price.\n", text, sizeof(text));
  int text_order = strcmp(text, "Error: no price.\n");
  size_t failure_count = unit_test_report(TAKE, length == 17 && text_order == 0, "the message of one call, letter by letter");
  fputs("between, ", stderr);
  length = keep_text("", text, sizeof(text));
  failure_count += unit_test_report(TAKE, length == 0 && text[0] == '\0', "a call that prints nothing");
  fputs("after.", stderr);
  return failure_count + end_test(real_errors, "before, between, after.", "the standard error works again after each call");
}

/**
 * Check a call that prints a zero byte, and the byte 0xFF.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_bytes(void) {
  int real_errors = start_test();
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  char text[TEXT_SIZE] = "not empty";
  int status = unit_test_keep_errors(KEPT_FOLDER);
  failure_count += unit_test_report(KEEP, status == 0, "the errors are kept");
  fwrite("a\0\xFF", 1, 3, stderr);
  long length = unit_test_take_errors(text, sizeof(text));
  int byte_order = memcmp(text, "a\0\xFF", 4);
  failure_count += unit_test_report(TAKE, length == 3 && byte_order == 0, "a zero byte inside, and the byte 0xFF");
  char path[PATH_SIZE];
  size_t file_count = find_kept_file(path);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_report(TAKE, file_count == 0 && next_count == open_count, "the file is removed, and nothing stays open");
  return failure_count + end_test(real_errors, "", "no byte reaches the standard error");
}

/**
 * Check the file for the errors: its name, and that a program which the test starts gets
 * no way around it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_kept_file(void) {
  int real_errors = start_test();
  size_t inherited_count = 0;
  size_t failure_count = unit_test_count_inherited_files(&inherited_count);
  int status = unit_test_keep_errors(KEPT_FOLDER);
  size_t next_count = 0;
  failure_count += unit_test_count_inherited_files(&next_count);
  char path[PATH_SIZE];
  size_t file_count = find_kept_file(path);
  size_t path_length = strlen(path);
  int name_order = strncmp(path, KEPT_FOLDER "/errors-", 12);
  char text[TEXT_SIZE];
  long length = unit_test_take_errors(text, sizeof(text));
  failure_count += unit_test_report(KEEP, file_count == 1 && name_order == 0 && path_length == 18, "one file, such as errors-a1b2c3");
  failure_count += unit_test_report(KEEP, status == 0 && length == 0 && next_count == inherited_count, "a program that the test starts doesn't get the way back");
  return failure_count + end_test(real_errors, "", "nothing of it reaches the standard error");
}

/**
 * Keep errors in a process of its own, which crashes before it takes them.
 *
 * @return int
 *   0 when it ended as planned; otherwise 1.
 */
static int crash_with_errors(void) {
  pid_t process = fork();
  if (process == 0) {
    // When it fails, the test finds no file.
    (void)unit_test_keep_errors(KEPT_FOLDER);
    fputs("the other run", stderr);
    pid_t itself = getpid();
    kill(itself, SIGKILL);
  }
  int status = 0;
  pid_t ended_process = waitpid(process, &status, 0);
  return (ended_process == process && WIFSIGNALED(status)) ? 0 : 1;
}

/**
 * Check two runs in the same folder: one that crashed, whose file stays, and one that
 * goes on.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_two_runs(void) {
  int real_errors = start_test();
  int crash_status = crash_with_errors();
  char crash_path[PATH_SIZE];
  size_t file_count = find_kept_file(crash_path);
  size_t failure_count = unit_test_report(KEEP, crash_status == 0 && file_count == 1, "the file stays when the program crashes");
  char text[TEXT_SIZE] = "";
  long length = keep_text("this run", text, sizeof(text));
  int text_order = strcmp(text, "this run");
  failure_count += unit_test_report(TAKE, length == 8 && text_order == 0, "a run gets its own errors only");
  bool is_held = unit_test_has_file_bytes(crash_path, "the other run", 13);
  failure_count += unit_test_report(TAKE, is_held, "the file of the other run is still there");
  remove(crash_path);
  return failure_count + end_test(real_errors, "", "nothing of two runs reaches the standard error");
}

/**
 * Check a text that is longer than its room.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_rooms(void) {
  int real_errors = start_test();
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(room_cases) / sizeof(room_cases[0]); i++) {
    const struct room_case *room = &room_cases[i];
    char text[TEXT_SIZE];
    memset(text, 'z', sizeof(text));
    long length = keep_text("Error: x", text, room->size);
    int text_order = memcmp(text, room->expected, room->size);
    failure_count += unit_test_report(TAKE, length == 8 && text_order == 0 && text[room->size] == 'z', room->name);
  }
  return failure_count + end_test(real_errors, "", "nothing of a text that is cut comes later");
}

/**
 * Check a standard error with a buffer: what waits in it belongs to the call that
 * wrote it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_buffer(void) {
  int real_errors = start_test();
  char buffer[BUFSIZ];
  setvbuf(stderr, buffer, _IOFBF, sizeof(buffer));
  char text[TEXT_SIZE] = "";
  fputs("before, ", stderr);
  long length = keep_text("kept", text, sizeof(text));
  fputs("after.", stderr);
  int text_order = strcmp(text, "kept");
  size_t failure_count = unit_test_report(TAKE, length == 4 && text_order == 0, "only the errors of the call, with a buffer");
  failure_count += end_test(real_errors, "before, after.", "what waited in the buffer goes to the standard error");

  // The buffer ends with this function.
  setvbuf(stderr, NULL, _IONBF, 0);
  return failure_count;
}

/**
 * Check a second start before the end, and an end without a start.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_order(void) {
  int real_errors = start_test();
  char text[TEXT_SIZE] = "not empty";
  long length = unit_test_take_errors(text, sizeof(text));
  size_t failure_count = unit_test_report(TAKE, length == -1 && text[0] == '\0', "nothing is kept: -1, and an empty text");

  int status = unit_test_keep_errors(KEPT_FOLDER);
  fputs("one ", stderr);
  int second_status = unit_test_keep_errors(KEPT_FOLDER);
  char path[PATH_SIZE];
  size_t file_count = find_kept_file(path);
  failure_count += unit_test_report(KEEP, status == 0 && second_status == 1 && file_count == 1, "a second start is refused, and makes no file");
  fputs("two", stderr);
  length = unit_test_take_errors(text, sizeof(text));
  int text_order = strcmp(text, "one two");
  failure_count += unit_test_report(TAKE, length == 7 && text_order == 0, "the first start goes on after a second one");
  return failure_count + end_test(real_errors, "", "nothing of a second start reaches the standard error");
}

/**
 * Check what unit_test_keep_errors() refuses: nothing changes then.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_starts(void) {
  int real_errors = start_test();
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  for (size_t i = 0; i < sizeof(refused_start_cases) / sizeof(refused_start_cases[0]); i++) {
    const struct refused_start_case *line = &refused_start_cases[i];
    system_wrapper_fail(line->call);
    int status = unit_test_keep_errors(line->folder);
    system_wrapper_fail(SYSTEM_CALL_NONE);
    failure_count += unit_test_report(KEEP, status == 1, line->name);
  }
  char path[PATH_SIZE];
  size_t file_count = find_kept_file(path);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_report(KEEP, next_count == open_count && file_count == 0, "a refusal leaves no file behind, and none open");
  char text[TEXT_SIZE];
  long length = unit_test_take_errors(text, sizeof(text));
  failure_count += unit_test_report(TAKE, length == -1, "nothing is kept after a refusal");
  fputs("still here", stderr);
  return failure_count + end_test(real_errors, "still here", "a refused start leaves the standard error alone");
}

/**
 * Check an empty text as the folder: joined with a name, it would be a path at the root,
 * where most users can't write. So the refusal alone doesn't show that the library asks.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_empty_folder(void) {
  size_t names_before = system_wrapper_name_count();
  int status = unit_test_keep_errors("");
  size_t name_count = system_wrapper_name_count() - names_before;
  return unit_test_report(KEEP, status == 1 && name_count == 0, "an empty text as the folder, and no file is tried at the root");
}

/**
 * Check a standard input that is closed: the way back doesn't take its place, where the
 * program would read from it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_closed_input(void) {
  int real_input = dup(STDIN_FILENO);
  if (real_input == -1) {
    return unit_test_report(KEEP, false, "there is a standard input for the test");
  }
  int real_errors = start_test();
  close(STDIN_FILENO);
  int status = unit_test_keep_errors(KEPT_FOLDER);
  int flags = fcntl(STDIN_FILENO, F_GETFD);
  char text[TEXT_SIZE];
  long length = unit_test_take_errors(text, sizeof(text));
  dup2(real_input, STDIN_FILENO);
  close(real_input);
  size_t failure_count = unit_test_report(KEEP, status == 0 && length == 0 && flags == -1, "a standard input that is closed stays closed");
  return failure_count + end_test(real_errors, "", "nothing reaches the standard error with a closed input");
}

/**
 * Check a standard error that is closed: it has no way back, and the file doesn't take
 * its place.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_closed_errors(void) {
  int real_errors = start_test();
  int error_number = fileno(stderr);
  close(error_number);
  int status = unit_test_keep_errors(KEPT_FOLDER);
  char path[PATH_SIZE];
  size_t file_count = find_kept_file(path);
  size_t failure_count = unit_test_report(KEEP, status == 1 && file_count == 0, "a standard error that is closed, and no file is made");
  return failure_count + end_test(real_errors, "", "nothing reaches a standard error that is closed");
}

/**
 * Check an end that has no room for the text: the standard error is back all the same.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_rooms(void) {
  int real_errors = start_test();
  long length = keep_text("lost", NULL, TEXT_SIZE);
  char path[PATH_SIZE];
  size_t file_count = find_kept_file(path);
  size_t failure_count = unit_test_report(TAKE, length == -1 && file_count == 0, "no text, and the file is removed");
  int status = unit_test_keep_errors(KEPT_FOLDER);
  failure_count += unit_test_report(TAKE, status == 0, "without a text, the standard error comes back too");
  char text[TEXT_SIZE] = "not empty";
  length = unit_test_take_errors(text, 0);
  failure_count += unit_test_report(TAKE, length == -1 && text[0] == 'n', "no room at all");
  fputs("back", stderr);
  return failure_count + end_test(real_errors, "back", "the standard error is back without a room");
}

/**
 * Check a file for the errors that is gone, and a folder in its place.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_lost_files(void) {
  int real_errors = start_test();
  char text[TEXT_SIZE] = "not empty";
  char path[PATH_SIZE];
  int status = unit_test_keep_errors(KEPT_FOLDER);
  status += (remove_kept_file(path) == 0) ? 0 : 1;
  long length = unit_test_take_errors(text, sizeof(text));
  size_t failure_count = unit_test_report(TAKE, status == 0 && length == -1 && text[0] == '\0', "a file that is gone");

  text[0] = 'n';
  status = unit_test_keep_errors(KEPT_FOLDER);
  status += (remove_kept_file(path) == 0) ? 0 : 1;

  // A folder can be opened, and fails only when it is read.
  status += mkdir(path, S_IRWXU);
  length = unit_test_take_errors(text, sizeof(text));
  failure_count += unit_test_report(TAKE, status == 0 && length == -1 && text[0] == '\0', "a file that can't be read");
  fputs("back", stderr);
  return failure_count + end_test(real_errors, "back", "the standard error is back after a -1");
}

/**
 * Check a file for the errors that fails in the middle.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_unfinished_file(void) {
  int real_errors = start_test();
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  int writing_end = -1;
  FILE *unfinished = unit_test_open_unfinished_pipe("half", &writing_end);
  system_wrapper_give(unfinished);
  char text[TEXT_SIZE] = "not empty";
  long length = keep_text("", text, sizeof(text));
  failure_count += unit_test_report(TAKE, unfinished != NULL && length == -1 && text[0] == '\0', "a file that fails in the middle leaves no text");
  close(writing_end);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_report(TAKE, next_count == open_count, "nothing stays open after a file that can't be read");
  return failure_count + end_test(real_errors, "", "nothing of an unreadable file reaches the standard error");
}

/**
 * Check a disk that is full: the errors are lost, and the call says so.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_full_disk(void) {
  int real_errors = start_test();
  char text[TEXT_SIZE] = "not empty";
  int status = unit_test_keep_errors(KEPT_FOLDER);
  int full_disk = open("/dev/full", O_WRONLY);
  replace_errors(full_disk);
  fputs("no room", stderr);
  long length = unit_test_take_errors(text, sizeof(text));
  bool has_error = (ferror(stderr) != 0);
  size_t failure_count = unit_test_report(TAKE, status == 0 && length == -1 && text[0] == '\0', "a full disk is told");
  failure_count += unit_test_report(TAKE, !has_error, "a full disk is forgotten");

  // Nothing can be read from the standard error, so this leaves a failure in it.
  int character = fgetc(stderr);
  length = keep_text("Error: x", text, sizeof(text));
  failure_count += unit_test_report(TAKE, character == EOF && length == 8, "a failure before the call doesn't count");
  return failure_count + end_test(real_errors, "", "nothing of a full disk reaches the standard error");
}

/**
 * Check a system that refuses to write the buffer, or to bring the standard error back.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_system_failures(void) {
  int real_errors = start_test();
  char text[TEXT_SIZE] = "not empty";
  int status = unit_test_keep_errors(KEPT_FOLDER);
  system_wrapper_fail(SYSTEM_CALL_FFLUSH);
  long length = unit_test_take_errors(text, sizeof(text));
  system_wrapper_fail(SYSTEM_CALL_NONE);
  size_t failure_count = unit_test_report(TAKE, status == 0 && length == -1 && text[0] == '\0', "a text that is still in the buffer can't be written");

  status = unit_test_keep_errors(KEPT_FOLDER);
  fputs("kept", stderr);
  system_wrapper_fail(SYSTEM_CALL_DUP2);
  length = unit_test_take_errors(text, sizeof(text));
  system_wrapper_fail(SYSTEM_CALL_NONE);
  failure_count += unit_test_report(TAKE, status == 0 && length == -1, "the standard error can't come back");
  length = unit_test_take_errors(text, sizeof(text));
  int text_order = strcmp(text, "kept");
  failure_count += unit_test_report(TAKE, length == 4 && text_order == 0, "the errors are still kept when the standard error can't come back");
  return failure_count + end_test(real_errors, "", "nothing of it reaches the standard error after a failure");
}

/** {@inheritdoc} */
int run_error_unit_tests(void) {
  size_t failure_count = check_two_calls();
  failure_count += check_bytes();
  failure_count += check_kept_file();
  failure_count += check_two_runs();
  failure_count += check_rooms();
  failure_count += check_buffer();
  failure_count += check_order();
  failure_count += check_refused_starts();
  failure_count += check_empty_folder();
  failure_count += check_closed_input();
  failure_count += check_closed_errors();
  failure_count += check_missing_rooms();
  failure_count += check_lost_files();
  failure_count += check_unfinished_file();
  failure_count += check_full_disk();
  failure_count += check_system_failures();
  if (failure_count > 0) {
    printf("%zu checks of the errors failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
