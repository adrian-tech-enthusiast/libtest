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
 * @brief The tests of checking what one call writes to the standard error.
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
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * What the lines of the function start with.
 */
#define ERRORS "unit_test_error_text()"

/**
 * The folder in which a test runs. It is there during one test, and has to be empty at its end.
 */
#define KEPT_FOLDER "kept"

/**
 * The file that stands for the standard error of the program during one test, as seen from that
 * folder.
 */
#define OUTER_PATH "../outer.txt"

/**
 * The room for the lines of one or two checks.
 */
#define LINES_SIZE 256

/**
 * The room for the name of a file, and for the name of a check.
 */
#define NAME_SIZE 256

/**
 * What a call finds out about the file for its errors while it runs.
 */
struct kept_file {

  /**
   * How many files are in the folder.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The name of the last one.
   *
   * @var char name[NAME_SIZE].
   */
  char name[NAME_SIZE];

  /**
   * How many open files a program would get that starts now.
   *
   * @var size_t inherited_count.
   */
  size_t inherited_count;

  /**
   * How many failures there were on the way.
   *
   * @var size_t failure_count.
   */
  size_t failure_count;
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
 * Go to a new folder, and put a file outside of it in the place of the standard error, so that a
 * test sees what goes to which of them.
 *
 * @return int
 *   The number that leads back to the real standard error; -1 when a step fails, and the checks at
 *   the end of the test fail then.
 */
static int start_test(void) {
  if (mkdir(KEPT_FOLDER, S_IRWXU) != 0 || chdir(KEPT_FOLDER) != 0) {
    return -1;
  }
  int error_number = fileno(stderr);
  int real_errors = dup(error_number);
  int outer_file = open(OUTER_PATH, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
  replace_errors(outer_file);
  return real_errors;
}

/**
 * Bring the real standard error back, compare what went to the file in its place, and leave the
 * folder.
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
  unit_test_begin_case(name);
  size_t failure_count = unit_test_file_text("the standard error", OUTER_PATH, expected);
  remove(OUTER_PATH);

  // Only an empty folder can be removed.
  int leave_status = chdir("..");
  int remove_status = rmdir(KEPT_FOLDER);
  failure_count += unit_test_bool("no file is left in the folder", leave_status == 0 && remove_status == 0, true);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the errors of a call, and the line of this check.
 *
 * @param const char *name
 *   What the case shows.
 * @param const char *expected
 *   What the call has to write.
 * @param unit_test_call_function call
 *   The call.
 * @param void *context
 *   What it gets.
 * @param const char *lines
 *   The lines that have to be printed for the check "the errors".
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_call(const char *name, const char *expected, unit_test_call_function call, void *context, const char *lines) {
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_error_text("the errors", expected, call, context);

  // The call can let a function of the system fail behind it.
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  unit_test_begin_case(name);
  size_t failure_count = unit_test_text("the lines", printed, lines);
  const char *failed_line = strstr(lines, "[Failed]");
  size_t expected_result = (failed_line != NULL) ? 1 : 0;
  failure_count += unit_test_size("the number of failures", result, expected_result);
  unit_test_end_case();
  return failure_count;
}

/**
 * Write a text to the standard error.
 *
 * @param void *context
 *   The text.
 */
static void write_text(void *context) {
  const char *text = context;
  fputs(text, stderr);
}

/**
 * Count the calls, and write nothing.
 *
 * @param void *context
 *   The size_t that counts them.
 */
static void count_calls(void *context) {
  size_t *call_count = context;
  (*call_count)++;
}

/**
 * Check calls, one after the other: the message of each one, and that the standard error works
 * between them.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_messages(void) {
  int real_errors = start_test();
  char message[] = "Error: no price.\n";
  char nothing[] = "";
  fputs("before, ", stderr);
  size_t failure_count = check_call("the message of one call, letter by letter", "Error: no price.\n", write_text, message, "[Passed] the errors.\n");
  fputs("between, ", stderr);
  failure_count += check_call("a call that prints nothing", "", write_text, nothing, "[Passed] the errors.\n");
  failure_count += check_call("another message", "Error: no price!\n", write_text, message, "[Failed] the errors: at index 15, it is \"Error: no price.<0a>\", and \"Error: no price!<0a>\" is expected.\n");
  failure_count += check_call("a message, where nothing is expected", "", write_text, message, "[Failed] the errors: at index 0, it is \"Error: no price.<0a>\", and \"\" is expected.\n");
  failure_count += check_call("nothing, where a message is expected", "Error", write_text, nothing, "[Failed] the errors: at index 0, it is \"\", and \"Error\" is expected.\n");
  fputs("after.", stderr);
  return failure_count + end_test(real_errors, "before, between, after.", "the standard error works again after each call");
}

/**
 * Write a zero byte, and the byte 0xFF.
 *
 * @param void *context
 *   Isn't used.
 */
static void write_bytes(void *context) {
  (void)context;
  fwrite("a\0\xFF", 1, 3, stderr);
}

/**
 * Check a call that prints a zero byte, and the byte 0xFF: they are more than the text before them.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_bytes(void) {
  int real_errors = start_test();
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  failure_count += check_call("a zero byte inside, and the byte 0xFF", "a", write_bytes, NULL, "[Failed] the errors: at index 1, it is \"a<00><ff>\", and \"a\" is expected.\n");
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_size(ERRORS ": nothing stays open", next_count, open_count);
  return failure_count + end_test(real_errors, "", "no byte reaches the standard error");
}

/**
 * Find the files in the folder of the test.
 *
 * @param struct kept_file *found
 *   Receives their number, and the name of the last one; an empty text when there is none.
 */
static void find_files(struct kept_file *found) {
  found->count = 0;
  found->name[0] = '\0';
  DIR *folder = opendir(".");
  if (folder == NULL) {
    return;
  }
  for (const struct dirent *entry = readdir(folder); entry != NULL; entry = readdir(folder)) {
    if (entry->d_name[0] != '.') {
      (void)snprintf(found->name, NAME_SIZE, "%s", entry->d_name); // The longest name of Linux fits.
      found->count++;
    }
  }
  closedir(folder);
}

/**
 * Look for the file for the errors, and count the files that a program would get.
 *
 * @param void *context
 *   The struct kept_file, which receives both.
 */
static void look_around(void *context) {
  struct kept_file *found = context;
  find_files(found);
  found->failure_count = unit_test_count_inherited_files(&found->inherited_count);
}

/**
 * Check the file for the errors: its name, and that a program which the call starts gets no way
 * around it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_kept_file(void) {
  int real_errors = start_test();
  size_t inherited_count = 0;
  size_t failure_count = unit_test_count_inherited_files(&inherited_count);
  struct kept_file found = {.count = 0};

  // A kept output would have open files of its own.
  failure_count += unit_test_error_text("a call that looks for the file", "", look_around, &found);
  size_t name_length = strlen(found.name);
  int name_order = strncmp(found.name, "errors-", 7);
  failure_count += unit_test_report(ERRORS, "one file, such as errors-a1b2c3", found.count == 1 && name_order == 0 && name_length == 13);
  failure_count += found.failure_count;
  failure_count += unit_test_size(ERRORS ": a program that the call starts doesn't get the way back", found.inherited_count, inherited_count);
  return failure_count + end_test(real_errors, "", "nothing of it reaches the standard error");
}

/**
 * Write a text, and end the process as a crash does.
 *
 * @param void *context
 *   Isn't used.
 */
static void crash(void *context) {
  (void)context;
  fputs("the other run", stderr);
  pid_t itself = getpid();
  kill(itself, SIGKILL);
}

/**
 * Check the errors of a call that crashes, in a process of its own.
 *
 * @return int
 *   0 when it ended as planned; otherwise 1.
 */
static int crash_with_errors(void) {
  pid_t process = fork();
  if (process == 0) {
    (void)unit_test_error_text("a crash", "", crash, NULL); // The call ends the process.

    // Without a file for its errors, the call isn't made, and the test finds no file.
    crash(NULL);
  }
  int status = 0;
  pid_t ended_process = waitpid(process, &status, 0);
  return (ended_process == process && WIFSIGNALED(status)) ? 0 : 1;
}

/**
 * Check two runs in the same folder: one that crashed, whose file stays, and one that goes on.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_two_runs(void) {
  int real_errors = start_test();
  int crash_status = crash_with_errors();
  struct kept_file found = {.count = 0};
  find_files(&found);
  size_t failure_count = unit_test_report(ERRORS, "the file stays when the program crashes", crash_status == 0 && found.count == 1);
  char message[] = "this run";
  failure_count += check_call("a run gets its own errors only", "this run", write_text, message, "[Passed] the errors.\n");
  failure_count += unit_test_file_text(ERRORS ": the file of the other run is still there", found.name, "the other run");
  remove(found.name);
  return failure_count + end_test(real_errors, "", "nothing of two runs reaches the standard error");
}

/**
 * Check a standard error with a buffer: what waits in it belongs to the call that wrote it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_buffer(void) {
  int real_errors = start_test();
  char buffer[BUFSIZ];
  setvbuf(stderr, buffer, _IOFBF, sizeof(buffer));
  fputs("before, ", stderr);
  char message[] = "kept";
  size_t failure_count = check_call("only the errors of the call, with a buffer", "kept", write_text, message, "[Passed] the errors.\n");
  fputs("after.", stderr);
  failure_count += end_test(real_errors, "before, after.", "what waited in the buffer goes to the standard error");

  // The buffer ends with this function.
  setvbuf(stderr, NULL, _IONBF, 0);
  return failure_count;
}

/**
 * Write a text, and check the errors of a call in between.
 *
 * @param void *context
 *   The size_t that receives what this check gives.
 */
static void check_inside(void *context) {
  size_t *result = context;
  char message[] = "inside ";
  fputs("one ", stderr);
  *result = unit_test_error_text("the second call", "inside ", write_text, message);
  fputs("two", stderr);
}

/**
 * Check a call that keeps errors itself: both checks fail, and the next one works again.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_second_call(void) {
  int real_errors = start_test();
  size_t result = 0;
  size_t failure_count = check_call("a call that keeps errors itself", "one two", check_inside, &result, "[Failed] the second call: the errors of another call are kept already.\n[Failed] the errors: the call keeps errors itself.\n");
  failure_count += unit_test_size(ERRORS ": the second call is refused", result, 1);
  char message[] = "alone";
  failure_count += check_call("the call after it", "alone", write_text, message, "[Passed] the errors.\n");
  return failure_count + end_test(real_errors, "", "nothing of a second call reaches the standard error");
}

/**
 * Check a call whose errors can't be kept: it isn't made, and nothing changes.
 *
 * @param const char *name
 *   What the case shows.
 * @param enum system_call failing_call
 *   The function of the system that fails.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_call(const char *name, enum system_call failing_call) {
  size_t call_count = 0;
  struct kept_output output;
  kept_output_start(&output);
  system_wrapper_fail(failing_call);
  size_t result = unit_test_error_text("the errors", "", count_calls, &call_count);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  size_t failure_count = unit_test_text(name, printed, "[Failed] the errors: the errors can't be kept.\n");
  return failure_count + unit_test_report(ERRORS, name, result == 1 && call_count == 0);
}

/**
 * Check what the system refuses at the start.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_starts(void) {
  int real_errors = start_test();
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  failure_count += check_refused_call("what waits in the buffer can't be written", SYSTEM_CALL_FFLUSH);
  failure_count += check_refused_call("there is no way back", SYSTEM_CALL_FCNTL);
  failure_count += check_refused_call("the file can't take the place of the standard error", SYSTEM_CALL_DUP2);
  struct kept_file found = {.count = 1};
  find_files(&found);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_report(ERRORS, "a refusal leaves no file behind, and none open", next_count == open_count && found.count == 0);
  fputs("still here", stderr);
  return failure_count + end_test(real_errors, "still here", "a refused start leaves the standard error alone");
}

/**
 * Check a folder that is gone, in which no file can be made.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_folder(void) {
  int status = mkdir("gone", S_IRWXU);
  status += chdir("gone");
  status += rmdir("../gone");
  size_t failure_count = check_refused_call("the folder of the program is gone", SYSTEM_CALL_NONE);
  status += chdir("..");
  return failure_count + unit_test_int(ERRORS ": there was such a folder", status, 0);
}

/**
 * Check a standard error that is closed: it has no way back, and the file doesn't take its place.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_closed_errors(void) {
  int real_errors = start_test();
  size_t call_count = 0;

  // The output is kept in a file, which would get the number of the closed error otherwise.
  struct kept_output output;
  kept_output_start(&output);
  int error_number = fileno(stderr);
  close(error_number);
  size_t result = unit_test_error_text("the errors", "", count_calls, &call_count);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  size_t failure_count = unit_test_text("a standard error that is closed", printed, "[Failed] the errors: the errors can't be kept.\n");
  failure_count += unit_test_report(ERRORS, "a standard error that is closed", result == 1 && call_count == 0);
  struct kept_file found = {.count = 1};
  find_files(&found);
  failure_count += unit_test_size(ERRORS ": no file is made for a standard error that is closed", found.count, 0);
  return failure_count + end_test(real_errors, "", "nothing reaches a standard error that is closed");
}

/**
 * Ask whether the standard input is closed.
 *
 * @param void *context
 *   The bool that receives the answer.
 */
static void look_at_input(void *context) {
  bool *is_closed = context;
  int flags = fcntl(STDIN_FILENO, F_GETFD);
  *is_closed = (flags == -1);
}

/**
 * Check a standard input that is closed: the way back doesn't take its place, where the program
 * would read from it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_closed_input(void) {
  int real_input = dup(STDIN_FILENO);
  if (real_input == -1) {
    return unit_test_report(ERRORS, "there is a standard input for the test", false);
  }
  int real_errors = start_test();

  // The output is kept in a file, which would get the number of the closed input otherwise.
  struct kept_output output;
  kept_output_start(&output);
  close(STDIN_FILENO);
  bool is_closed = false;
  size_t result = unit_test_error_text("the errors", "", look_at_input, &is_closed);

  // The lowest free number is the one of the standard input again. dup2() would say the same, but
  // gcc's analyzer refuses it for a number that was closed.
  int restored_number = fcntl(real_input, F_DUPFD, STDIN_FILENO);
  close(real_input);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  size_t failure_count = unit_test_report(ERRORS, "a standard input that is closed stays closed", result == 0 && is_closed);
  failure_count += unit_test_int(ERRORS ": the standard input of the test is back", restored_number, STDIN_FILENO);
  return failure_count + end_test(real_errors, "", "nothing reaches the standard error with a closed input");
}

/**
 * Check what is missing in the call itself.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_parts(void) {
  int real_errors = start_test();
  size_t call_count = 0;
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_error_text(NULL, "", count_calls, &call_count);
  result += unit_test_error_text("no text", NULL, count_calls, &call_count);
  result += unit_test_error_text("no call", "", NULL, &call_count);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  size_t failure_count = unit_test_text("a name, a text and a call that are missing", printed, "[Failed] a check has no name.\n[Failed] no text: the expected text is missing.\n[Failed] no call: the call is missing.\n");
  failure_count += unit_test_report(ERRORS, "each of them is refused, and no call is made", result == 3 && call_count == 0);
  return failure_count + end_test(real_errors, "", "nothing of a refused call reaches the standard error");
}

/**
 * Remove the file for the errors, as somebody else could.
 *
 * @param void *context
 *   The struct kept_file, which receives its name.
 */
static void remove_file(void *context) {
  struct kept_file *found = context;
  find_files(found);
  remove(found->name);
}

/**
 * Put a folder in the place of the file for the errors.
 *
 * @param void *context
 *   The struct kept_file, which receives its name.
 */
static void replace_file(void *context) {
  struct kept_file *found = context;
  remove_file(context);

  // A folder can be opened, and fails only when it is read.
  mkdir(found->name, S_IRWXU);
}

/**
 * Check a file for the errors that is gone, a folder in its place, and one that fails in the
 * middle.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_lost_files(void) {
  int real_errors = start_test();
  struct kept_file found = {.count = 0};
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_error_text("the errors", "", remove_file, &found);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  char line[LINES_SIZE + NAME_SIZE];
  (void)snprintf(line, sizeof(line), "[Failed] the errors: \"%s\" can't be opened.\n", found.name); // The name fits.
  size_t failure_count = unit_test_text("a file that is gone", printed, line);
  failure_count += unit_test_size(ERRORS ": a file that is gone", result, 1);
  failure_count += check_call("a file that can't be read", "", replace_file, &found, "[Failed] the errors: at index 0, the stream can't be read.\n");
  size_t open_count = 0;
  failure_count += unit_test_count_open_files(&open_count);
  int writing_end = -1;
  FILE *unfinished = unit_test_open_unfinished_pipe("half", &writing_end);
  system_wrapper_give(unfinished);
  char nothing[] = "";
  failure_count += check_call("a file that fails in the middle", "half", write_text, nothing, "[Failed] the errors: at index 4, the stream can't be read.\n");
  close(writing_end);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_size(ERRORS ": nothing stays open after a file that can't be read", next_count, open_count);
  fputs("back", stderr);
  return failure_count + end_test(real_errors, "back", "the standard error is back after a file that is lost");
}

/**
 * Put a full disk in the place of the file for the errors, and write to it.
 *
 * @param void *context
 *   Isn't used.
 */
static void fill_disk(void *context) {
  (void)context;
  int full_disk = open("/dev/full", O_WRONLY);
  replace_errors(full_disk);
  fputs("no room", stderr);
}

/**
 * Check a disk that is full: the errors are lost, and the check says so.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_full_disk(void) {
  int real_errors = start_test();
  size_t failure_count = check_call("a full disk is told", "", fill_disk, NULL, "[Failed] the errors: the errors can't be written to their file.\n");
  bool has_error = (ferror(stderr) != 0);
  failure_count += unit_test_report(ERRORS, "a full disk is forgotten", !has_error);

  // Nothing can be read from the standard error, so this leaves a failure in it.
  int character = fgetc(stderr);
  failure_count += unit_test_int("there is a failure before the call", character, EOF);
  char message[] = "Error: x";
  failure_count += check_call("a failure before the call doesn't count", "Error: x", write_text, message, "[Passed] the errors.\n");
  return failure_count + end_test(real_errors, "", "nothing of a full disk reaches the standard error");
}

/**
 * Let a function of the system fail from here on.
 *
 * @param void *context
 *   The enum system_call.
 */
static void fail_system(void *context) {
  const enum system_call *call = context;
  system_wrapper_fail(*call);
}

/**
 * Check a standard error that can't come back: the file stays for what the program writes to it
 * later, and the line names it. The test removes it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_lost_way_back(void) {
  enum system_call replace = SYSTEM_CALL_DUP2;
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_error_text("the errors", "", fail_system, &replace);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  struct kept_file found = {.count = 0};
  find_files(&found);

  // The line has the name of the file in it.
  char expected[LINES_SIZE + NAME_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] the errors: the standard error can't come back, and \"%s\" keeps what the program writes to it from now on.\n", found.name);
  size_t failure_count = unit_test_text("the standard error can't come back", printed, expected);
  int remove_status = remove(found.name);
  bool is_kept = found.count == 1 && remove_status == 0;
  return failure_count + unit_test_report(ERRORS, "the standard error can't come back", result == 1 && is_kept);
}

/**
 * Check a system that refuses to write the buffer, or to bring the standard error back.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_system_failures(void) {
  int real_errors = start_test();
  size_t open_count = 0;
  size_t failure_count = unit_test_count_open_files(&open_count);
  enum system_call flush = SYSTEM_CALL_FFLUSH;
  failure_count += check_call("a text that is still in the buffer can't be written", "", fail_system, &flush, "[Failed] the errors: the errors can't be written to their file.\n");
  failure_count += check_lost_way_back();
  struct kept_file found = {.count = 1};
  find_files(&found);
  size_t next_count = 0;
  failure_count += unit_test_count_open_files(&next_count);
  failure_count += unit_test_report(ERRORS, "no file stays after a failure, and none is open", next_count == open_count && found.count == 0);
  return failure_count + end_test(real_errors, "", "nothing of it reaches the standard error after a failure");
}

/** {@inheritdoc} */
size_t run_error_unit_tests(void) {
  size_t failure_count = check_messages();
  failure_count += check_bytes();
  failure_count += check_kept_file();
  failure_count += check_two_runs();
  failure_count += check_buffer();
  failure_count += check_second_call();
  failure_count += check_refused_starts();
  failure_count += check_missing_folder();
  failure_count += check_closed_input();
  failure_count += check_closed_errors();
  failure_count += check_missing_parts();
  failure_count += check_lost_files();
  failure_count += check_full_disk();
  failure_count += check_system_failures();
  return failure_count;
}
