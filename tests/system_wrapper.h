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
 * @file system_wrapper.h
 * @brief Let functions of the system fail for the tests, or give what a test has planned.
 */

#ifndef SYSTEM_WRAPPER_H
#define SYSTEM_WRAPPER_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <threads.h>
#include <time.h>

/**
 * A path where no file is.
 */
#define SYSTEM_WRAPPER_MISSING_PATH "file-that-is-missing"

/**
 * The functions of the system that a test can make fail.
 */
enum system_call {

  /**
   * None: all of them work.
   */
  SYSTEM_CALL_NONE,

  /**
   * setlocale() can't set a language, and still says which one is set.
   */
  SYSTEM_CALL_SETLOCALE,

  /**
   * tmpfile() gives NULL.
   */
  SYSTEM_CALL_TMPFILE,

  /**
   * fwrite() leaves out the last element.
   */
  SYSTEM_CALL_FWRITE,

  /**
   * fseek() fails.
   */
  SYSTEM_CALL_FSEEK,

  /**
   * pipe() fails.
   */
  SYSTEM_CALL_PIPE,

  /**
   * write() leaves out the last byte.
   */
  SYSTEM_CALL_WRITE,

  /**
   * fdopen() gives NULL.
   */
  SYSTEM_CALL_FDOPEN,

  /**
   * fopen() opens SYSTEM_WRAPPER_MISSING_PATH in the place of its path.
   */
  SYSTEM_CALL_FOPEN,

  /**
   * setvbuf() fails.
   */
  SYSTEM_CALL_SETVBUF,

  /**
   * fflush() fails, and writes nothing.
   */
  SYSTEM_CALL_FFLUSH,

  /**
   * dup2() fails.
   */
  SYSTEM_CALL_DUP2,

  /**
   * fcntl() can't set a flag, or give a file a second number.
   */
  SYSTEM_CALL_FCNTL,

  /**
   * getcwd() can't find out the folder.
   */
  SYSTEM_CALL_GETCWD,

  /**
   * chdir() can't go to a folder.
   */
  SYSTEM_CALL_CHDIR,

  /**
   * getrlimit() can't give a limit.
   */
  SYSTEM_CALL_GETRLIMIT,

  /**
   * setrlimit() can't change a limit, and errno is EPERM.
   */
  SYSTEM_CALL_SETRLIMIT,

  /**
   * thrd_join() waits for the thread, and doesn't say what it gave.
   */
  SYSTEM_CALL_THRD_JOIN,

  /**
   * clock_gettime() can't read the planned clock, which goes on.
   */
  SYSTEM_CALL_CLOCK_GETTIME,
};

/**
 * Let one function fail each time it is called, until this is called again.
 *
 * @param enum system_call call
 *   The function; SYSTEM_CALL_NONE lets all of them work.
 */
void system_wrapper_fail(enum system_call call);

/**
 * Let one of the next calls of malloc() give NULL. The count starts again each time
 * this function is called. Only that one call fails, so what prints behind it works.
 *
 * @param size_t call_number
 *   Which malloc() fails, counted from 1; 0 for none.
 */
void system_wrapper_fail_nth_malloc(size_t call_number);

/**
 * Let one of the next threads not start. The count starts again each time this function is
 * called.
 *
 * @param size_t thread_number
 *   Which thrd_create() fails, counted from 1; 0 for none.
 */
void system_wrapper_fail_nth_thread(size_t thread_number);

/**
 * Let thrd_create() wait a moment behind each thread that it has started, so that the thread can
 * begin before the next one starts. The count of system_wrapper_thread_count() starts again.
 *
 * @param bool is_slow
 *   1 to wait; 0 to go on at once.
 */
void system_wrapper_slow_threads(bool is_slow);

/**
 * Tell how many threads have started since the last call of system_wrapper_slow_threads(). A
 * thread may ask for it, too.
 *
 * @return size_t
 *   Their number.
 */
size_t system_wrapper_thread_count(void);

/**
 * Give clock_gettime() a planned clock in the place of the one that nobody can set. It starts
 * between two whole seconds, and is a quarter of a second later each time that somebody asks for
 * it. At a planned time a number grows by 1, as if another thread had come. A wait that asks for
 * another clock never sees it grow.
 *
 * @param atomic_size_t *number
 *   The number; NULL for the real clock again.
 * @param int arrival
 *   When it grows, in milliseconds from the start: a multiple of 250.
 */
void system_wrapper_plan_clock(atomic_size_t *number, int arrival);

/**
 * Give clock_gettime() a planned clock, as system_wrapper_plan_clock() does. At the planned time a
 * flag is set, as if another thread did it.
 *
 * @param atomic_bool *flag
 *   The flag; NULL for the real clock again.
 * @param int arrival
 *   When it is set, in milliseconds from the start: a multiple of 250.
 */
void system_wrapper_plan_flag(atomic_bool *flag, int arrival);

/**
 * Tell what the planned clock has said last.
 *
 * @return int
 *   The milliseconds from its start.
 */
int system_wrapper_clock_time(void);

/**
 * Give the size of the block that the last malloc() was asked for.
 *
 * @return size_t
 *   Its bytes; 0 before the first call.
 */
size_t system_wrapper_malloc_size(void);

/**
 * Let the next fopen() give a stream that the test has opened, whatever its path is.
 *
 * @param FILE *stream
 *   The stream. Whoever called fopen() closes it.
 */
void system_wrapper_give(FILE *stream);

/**
 * Let sysconf() give this value for _SC_OPEN_MAX, until
 * system_wrapper_restore_open_max() is called. The other names keep their real
 * answers.
 *
 * @param long value
 *   The number of open files to say is the limit; -1 and 0 give a count that
 *   can't be found out, and a number above 65,536 is cut to 65,536.
 */
void system_wrapper_open_max(long value);

/**
 * Let sysconf() give the real value for _SC_OPEN_MAX again.
 */
void system_wrapper_restore_open_max(void);

/**
 * Let a file seem to come and go: of the next questions about this file number, fcntl()
 * says to the first that a file is open, to the second that none is, and so on.
 *
 * @param int descriptor
 *   The file number. No file should have it.
 * @param size_t answer_count
 *   How many questions get such an answer.
 */
void system_wrapper_flicker(int descriptor, size_t answer_count);

/**
 * Tell how many times fcntl() was asked about a file number, with F_GETFD.
 *
 * @return size_t
 *   Their number in all calls since the program started.
 */
size_t system_wrapper_question_count(void);

/**
 * Tell how many times mkdtemp() and mkstemp() were called: each time, the system is asked
 * for a new name.
 *
 * @return size_t
 *   The number of calls since the program started.
 */
size_t system_wrapper_name_count(void);

/**
 * Take the place of tmpfile(). The linker sends each call of it here.
 *
 * @return FILE*
 *   The file; NULL when it can't be made.
 */
FILE* __wrap_tmpfile(void);

/**
 * Take the place of fwrite(). The linker sends each call of it here.
 *
 * @param const void *elements
 *   The elements.
 * @param size_t size
 *   The size of one.
 * @param size_t count
 *   How many there are, at least 1 when it has to fail.
 * @param FILE *stream
 *   Where they go.
 *
 * @return size_t
 *   How many were written.
 */
size_t __wrap_fwrite(const void *elements, size_t size, size_t count, FILE *stream);

/**
 * Take the place of fseek(). The linker sends each call of it here.
 *
 * @param FILE *stream
 *   The stream.
 * @param long offset
 *   How far to go.
 * @param int origin
 *   From where.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_fseek(FILE *stream, long offset, int origin);

/**
 * Take the place of pipe(). The linker sends each call of it here.
 *
 * @param int ends[2]
 *   Receives the end to read from, and the one to write to.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_pipe(int ends[2]);

/**
 * Take the place of write(). The linker sends each call of it here.
 *
 * @param int descriptor
 *   Where the bytes go.
 * @param const void *bytes
 *   The bytes.
 * @param size_t length
 *   How many there are, at least 1 when it has to fail.
 *
 * @return ssize_t
 *   How many were written; -1 when none could be.
 */
ssize_t __wrap_write(int descriptor, const void *bytes, size_t length);

/**
 * Take the place of fdopen(). The linker sends each call of it here.
 *
 * @param int descriptor
 *   The open file.
 * @param const char *mode
 *   How the stream uses it.
 *
 * @return FILE*
 *   The stream; NULL when it can't be made.
 */
FILE* __wrap_fdopen(int descriptor, const char *mode);

/**
 * Take the place of fopen(). The linker sends each call of it here.
 *
 * @param const char *path
 *   The file.
 * @param const char *mode
 *   How the stream uses it.
 *
 * @return FILE*
 *   The stream; NULL when it can't be opened.
 */
FILE* __wrap_fopen(const char *path, const char *mode);

/**
 * Take the place of setvbuf(). The linker sends each call of it here.
 *
 * @param FILE *stream
 *   The stream.
 * @param char *buffer
 *   The memory for its buffer.
 * @param int mode
 *   When the buffer is written.
 * @param size_t size
 *   The size of the buffer.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_setvbuf(FILE *stream, char *buffer, int mode, size_t size);

/**
 * Take the place of fflush(). The linker sends each call of it here.
 *
 * @param FILE *stream
 *   The stream whose buffer is written.
 *
 * @return int
 *   0 on success; EOF otherwise.
 */
int __wrap_fflush(FILE *stream);

/**
 * Take the place of dup2(). The linker sends each call of it here.
 *
 * @param int descriptor
 *   The open file.
 * @param int second_descriptor
 *   The second number for it.
 *
 * @return int
 *   The second number; -1 when it can't have it.
 */
int __wrap_dup2(int descriptor, int second_descriptor);

/**
 * Take the place of fcntl(). The linker sends each call of it here.
 *
 * @param int descriptor
 *   The open file.
 * @param int command
 *   F_SETFL, F_DUPFD_CLOEXEC or F_GETFD.
 * @param int number
 *   The flag for F_SETFL, or the lowest number for F_DUPFD_CLOEXEC; not read for F_GETFD,
 *   which is called without it.
 *
 * @return int
 *   What the command gives; -1 when it fails.
 */
int __wrap_fcntl(int descriptor, int command, int number);

/**
 * Take the place of sysconf(). The linker sends each call of it here.
 *
 * @param int name
 *   What to ask for.
 *
 * @return long
 *   The answer, or the value that system_wrapper_open_max() set for
 *   _SC_OPEN_MAX; -1 when the system can't give one.
 */
long __wrap_sysconf(int name);

/**
 * Take the place of malloc(). The linker sends each call of it here.
 *
 * @param size_t size
 *   How many bytes are wanted.
 *
 * @return void*
 *   The block; NULL when the count that system_wrapper_fail_nth_malloc() set
 *   names this call, or the system has no memory.
 */
void* __wrap_malloc(size_t size);

/**
 * Take the place of getcwd(). The linker sends each call of it here.
 *
 * @param char *path
 *   Receives the folder of the program.
 * @param size_t size
 *   Its room.
 *
 * @return char*
 *   The path; NULL when it can't be found out.
 */
char* __wrap_getcwd(char *path, size_t size);

/**
 * Take the place of __getcwd_chk(), and do what __wrap_getcwd() does. With _FORTIFY_SOURCE,
 * gcc calls this one in place of getcwd() where it can't prove that the size fits.
 *
 * @param char *path
 *   Receives the folder of the program.
 * @param size_t size
 *   Its room.
 * @param size_t room
 *   How many bytes the path has as gcc sees it; not used.
 *
 * @return char*
 *   The path; NULL when it can't be found out.
 */
char* __wrap___getcwd_chk(char *path, size_t size, size_t room);

/**
 * Take the place of chdir(). The linker sends each call of it here.
 *
 * @param const char *path
 *   The folder to go to.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_chdir(const char *path);

/**
 * Take the place of mkdtemp(). The linker sends each call of it here.
 *
 * @param char *path
 *   The path, which ends with XXXXXX. It gets the name of the new folder.
 *
 * @return char*
 *   The path; NULL when the folder can't be made.
 */
char* __wrap_mkdtemp(char *path);

/**
 * Take the place of mkstemp(). The linker sends each call of it here.
 *
 * @param char *path
 *   The path, which ends with XXXXXX. It gets the name of the new file.
 *
 * @return int
 *   The number of the open file; -1 when it can't be made.
 */
int __wrap_mkstemp(char *path);

/**
 * Take the place of getrlimit(). The linker sends each call of it here.
 *
 * @param int resource
 *   What the limit is for.
 * @param struct rlimit *limits
 *   Receives the limit.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_getrlimit(int resource, struct rlimit *limits);

/**
 * Take the place of setlocale(). The linker sends each call of it here.
 *
 * @param int category
 *   The part of the language.
 * @param const char *language
 *   The language, or NULL.
 *
 * @return char*
 *   The language that is set; NULL when it can't be set.
 */
char* __wrap_setlocale(int category, const char *language);

/**
 * Take the place of setrlimit(). The linker sends each call of it here.
 *
 * @param int resource
 *   What the limit is for.
 * @param const struct rlimit *limits
 *   The limit.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_setrlimit(int resource, const struct rlimit *limits);

/**
 * Take the place of thrd_create(). The linker sends each call of it here.
 *
 * @param thrd_t *thread
 *   Receives the thread.
 * @param thrd_start_t function
 *   What it runs.
 * @param void *argument
 *   What the function gets.
 *
 * @return int
 *   thrd_success, or what went wrong.
 */
int __wrap_thrd_create(thrd_t *thread, thrd_start_t function, void *argument);

/**
 * Take the place of thrd_join(). The linker sends each call of it here.
 *
 * @param thrd_t thread
 *   The thread to wait for.
 * @param int *result
 *   Receives what it gave.
 *
 * @return int
 *   thrd_success, or what went wrong.
 */
int __wrap_thrd_join(thrd_t thread, int *result);

/**
 * Take the place of clock_gettime(). The linker sends each call of it here.
 *
 * @param clockid_t clock
 *   Which clock it is.
 * @param struct timespec *now
 *   Receives the time.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __wrap_clock_gettime(clockid_t clock, struct timespec *now);

#endif // SYSTEM_WRAPPER_H
