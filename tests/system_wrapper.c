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
 * @file system_wrapper.c
 * @brief Let functions of the system fail for the tests, or give what a test has planned.
 */

/**
 * It replaces functions of POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <threads.h>
#include <unistd.h>
#include "system_wrapper.h"

/**
 * Call the system's tmpfile(), under the name that the linker gives it.
 *
 * @return FILE*
 *   The file; NULL when it can't be made.
 */
FILE* __real_tmpfile(void);

/**
 * Call the system's fwrite(), under the name that the linker gives it.
 *
 * @param const void *elements
 *   The elements.
 * @param size_t size
 *   The size of one.
 * @param size_t count
 *   How many there are.
 * @param FILE *stream
 *   Where they go.
 *
 * @return size_t
 *   How many were written.
 */
size_t __real_fwrite(const void *elements, size_t size, size_t count, FILE *stream);

/**
 * Call the system's fseek(), under the name that the linker gives it.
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
int __real_fseek(FILE *stream, long offset, int origin);

/**
 * Call the system's pipe(), under the name that the linker gives it.
 *
 * @param int ends[2]
 *   Receives the end to read from, and the one to write to.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __real_pipe(int ends[2]);

/**
 * Call the system's write(), under the name that the linker gives it.
 *
 * @param int descriptor
 *   Where the bytes go.
 * @param const void *bytes
 *   The bytes.
 * @param size_t length
 *   How many there are.
 *
 * @return ssize_t
 *   How many were written; -1 when none could be.
 */
ssize_t __real_write(int descriptor, const void *bytes, size_t length);

/**
 * Call the system's fdopen(), under the name that the linker gives it.
 *
 * @param int descriptor
 *   The open file.
 * @param const char *mode
 *   How the stream uses it.
 *
 * @return FILE*
 *   The stream; NULL when it can't be made.
 */
FILE* __real_fdopen(int descriptor, const char *mode);

/**
 * Call the system's fopen(), under the name that the linker gives it.
 *
 * @param const char *path
 *   The file.
 * @param const char *mode
 *   How the stream uses it.
 *
 * @return FILE*
 *   The stream; NULL when it can't be opened.
 */
FILE* __real_fopen(const char *path, const char *mode);

/**
 * Call the system's setvbuf(), under the name that the linker gives it.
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
int __real_setvbuf(FILE *stream, char *buffer, int mode, size_t size);

/**
 * Call the system's fflush(), under the name that the linker gives it.
 *
 * @param FILE *stream
 *   The stream whose buffer is written.
 *
 * @return int
 *   0 on success; EOF otherwise.
 */
int __real_fflush(FILE *stream);

/**
 * Call the system's dup2(), under the name that the linker gives it.
 *
 * @param int descriptor
 *   The open file.
 * @param int second_descriptor
 *   The second number for it.
 *
 * @return int
 *   The second number; -1 when it can't have it.
 */
int __real_dup2(int descriptor, int second_descriptor);

/**
 * Call the system's fcntl(), under the name that the linker gives it.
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
int __real_fcntl(int descriptor, int command, int number);

/**
 * Call the system's getcwd(), under the name that the linker gives it.
 *
 * @param char *path
 *   Receives the folder of the program.
 * @param size_t size
 *   Its room.
 *
 * @return char*
 *   The path; NULL when it can't be found out.
 */
char* __real_getcwd(char *path, size_t size);

/**
 * Call the system's chdir(), under the name that the linker gives it.
 *
 * @param const char *path
 *   The folder to go to.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __real_chdir(const char *path);

/**
 * Call the system's mkdtemp(), under the name that the linker gives it.
 *
 * @param char *path
 *   The path, which ends with XXXXXX. It gets the name of the new folder.
 *
 * @return char*
 *   The path; NULL when the folder can't be made.
 */
char* __real_mkdtemp(char *path);

/**
 * Call the system's mkstemp(), under the name that the linker gives it.
 *
 * @param char *path
 *   The path, which ends with XXXXXX. It gets the name of the new file.
 *
 * @return int
 *   The number of the open file; -1 when it can't be made.
 */
int __real_mkstemp(char *path);

/**
 * Call the system's sysconf(), under the name that the linker gives it.
 *
 * @param int name
 *   What to ask for.
 *
 * @return long
 *   The answer; -1 when the system can't give one.
 */
long __real_sysconf(int name);

/**
 * Call the system's malloc(), under the name that the linker gives it.
 *
 * @param size_t size
 *   How many bytes are wanted.
 *
 * @return void*
 *   The block; NULL when the system has no memory.
 */
void* __real_malloc(size_t size);

/**
 * Call the system's getrlimit(), under the name that the linker gives it.
 *
 * @param int resource
 *   What the limit is for.
 * @param struct rlimit *limits
 *   Receives the limit.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __real_getrlimit(int resource, struct rlimit *limits);

/**
 * Call the system's setlocale(), under the name that the linker gives it.
 *
 * @param int category
 *   The part of the language.
 * @param const char *language
 *   The language, or NULL.
 *
 * @return char*
 *   The language that is set; NULL when it can't be set.
 */
char* __real_setlocale(int category, const char *language);

/**
 * Call the system's setrlimit(), under the name that the linker gives it.
 *
 * @param int resource
 *   What the limit is for.
 * @param const struct rlimit *limits
 *   The limit.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __real_setrlimit(int resource, const struct rlimit *limits);

/**
 * Call the system's thrd_create(), under the name that the linker gives it.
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
int __real_thrd_create(thrd_t *thread, thrd_start_t function, void *argument);

/**
 * Call the system's thrd_join(), under the name that the linker gives it.
 *
 * @param thrd_t thread
 *   The thread to wait for.
 * @param int *result
 *   Receives what it gave.
 *
 * @return int
 *   thrd_success, or what went wrong.
 */
int __real_thrd_join(thrd_t thread, int *result);

/**
 * Call the system's clock_gettime(), under the name that the linker gives it.
 *
 * @param clockid_t clock
 *   Which clock it is.
 * @param struct timespec *now
 *   Receives the time.
 *
 * @return int
 *   0 on success; otherwise -1.
 */
int __real_clock_gettime(clockid_t clock, struct timespec *now);

/**
 * The function that fails.
 */
static enum system_call failing_call = SYSTEM_CALL_NONE;

/**
 * How many malloc() calls have been seen since the last call of
 * system_wrapper_fail_nth_malloc().
 */
static size_t malloc_call_count = 0;

/**
 * Which malloc() gives NULL, counted from 1; 0 when none does.
 */
static size_t malloc_fail_call = 0;

/**
 * How many threads were asked for since the last call of system_wrapper_fail_nth_thread().
 */
static size_t thread_call_count = 0;

/**
 * Which thrd_create() fails, counted from 1; 0 when none does.
 */
static size_t thread_fail_call = 0;

/**
 * true when thrd_create() waits a moment behind each thread; otherwise false.
 */
static bool is_thread_slow = false;

/**
 * How many threads have started. They may ask for it themselves.
 */
static atomic_size_t thread_count = 0;

/**
 * How many milliseconds later the planned clock is each time that somebody asks for it.
 */
#define CLOCK_STEP 250

/**
 * The milliseconds at which the planned clock starts: no whole second.
 */
#define CLOCK_START 750

/**
 * The number that grows at a time of the planned clock; NULL while the clock is the real one.
 */
static atomic_size_t *planned_number = NULL;

/**
 * The flag that is set at a time of the planned clock; NULL when there is none.
 */
static atomic_bool *planned_flag = NULL;

/**
 * When the number grows or the flag is set, in milliseconds from the start.
 */
static int planned_arrival = 0;

/**
 * What the planned clock says next, in milliseconds from the start.
 */
static int next_time = 0;

/**
 * How many bytes the last malloc() asked for.
 */
static size_t malloc_size = 0;

/**
 * What the next fopen() gives; NULL when it opens its path.
 */
static FILE *given_stream = NULL;

/**
 * The value to give for _SC_OPEN_MAX while one is set.
 */
static long open_max_value = 0;

/**
 * true while sysconf() has to give open_max_value for _SC_OPEN_MAX; otherwise false.
 */
static bool open_max_is_set = false;

/**
 * How many times fcntl() was asked about a file number.
 */
static size_t question_count = 0;

/**
 * How many times mkdtemp() and mkstemp() were called.
 */
static size_t name_count = 0;

/**
 * The file number that seems to come and go.
 */
static int flicker_descriptor = -1;

/**
 * How many more questions about it get such an answer.
 */
static size_t flicker_count = 0;

/**
 * true when the next answer is that a file is open.
 */
static bool flicker_is_open = false;

/** {@inheritdoc} */
void system_wrapper_fail(enum system_call call) {
  failing_call = call;
}

/** {@inheritdoc} */
void system_wrapper_fail_nth_malloc(size_t call_number) {
  malloc_call_count = 0;
  malloc_fail_call = call_number;
}

/** {@inheritdoc} */
void system_wrapper_fail_nth_thread(size_t thread_number) {
  thread_call_count = 0;
  thread_fail_call = thread_number;
}

/** {@inheritdoc} */
void system_wrapper_slow_threads(bool is_slow) {
  is_thread_slow = is_slow;
  atomic_store(&thread_count, 0);
}

/** {@inheritdoc} */
size_t system_wrapper_thread_count(void) {
  return atomic_load(&thread_count);
}

/** {@inheritdoc} */
void system_wrapper_plan_clock(atomic_size_t *number, int arrival) {
  planned_number = number;
  planned_arrival = arrival;
  next_time = 0;
}

/** {@inheritdoc} */
void system_wrapper_plan_flag(atomic_bool *flag, int arrival) {
  planned_flag = flag;
  planned_arrival = arrival;
  next_time = 0;
}

/** {@inheritdoc} */
int system_wrapper_clock_time(void) {
  return next_time - CLOCK_STEP;
}

/** {@inheritdoc} */
size_t system_wrapper_malloc_size(void) {
  return malloc_size;
}

/** {@inheritdoc} */
void system_wrapper_give(FILE *stream) {
  given_stream = stream;
}

/** {@inheritdoc} */
void system_wrapper_open_max(long value) {
  open_max_value = value;
  open_max_is_set = true;
}

/** {@inheritdoc} */
void system_wrapper_restore_open_max(void) {
  open_max_is_set = false;
}

/** {@inheritdoc} */
void system_wrapper_flicker(int descriptor, size_t answer_count) {
  flicker_descriptor = descriptor;
  flicker_count = answer_count;
  flicker_is_open = true;
}

/** {@inheritdoc} */
size_t system_wrapper_question_count(void) {
  return question_count;
}

/** {@inheritdoc} */
size_t system_wrapper_name_count(void) {
  return name_count;
}

/** {@inheritdoc} */
FILE* __wrap_tmpfile(void) {
  if (failing_call == SYSTEM_CALL_TMPFILE) {
    return NULL;
  }
  return __real_tmpfile();
}

/** {@inheritdoc} */
size_t __wrap_fwrite(const void *elements, size_t size, size_t count, FILE *stream) {
  if (failing_call == SYSTEM_CALL_FWRITE) {
    return __real_fwrite(elements, size, count - 1, stream);
  }
  return __real_fwrite(elements, size, count, stream);
}

/** {@inheritdoc} */
int __wrap_fseek(FILE *stream, long offset, int origin) {
  if (failing_call == SYSTEM_CALL_FSEEK) {
    return -1;
  }
  return __real_fseek(stream, offset, origin);
}

/** {@inheritdoc} */
int __wrap_pipe(int ends[2]) {
  if (failing_call == SYSTEM_CALL_PIPE) {
    return -1;
  }
  return __real_pipe(ends);
}

/** {@inheritdoc} */
ssize_t __wrap_write(int descriptor, const void *bytes, size_t length) {
  if (failing_call == SYSTEM_CALL_WRITE) {
    return __real_write(descriptor, bytes, length - 1);
  }
  return __real_write(descriptor, bytes, length);
}

/** {@inheritdoc} */
FILE* __wrap_fdopen(int descriptor, const char *mode) {
  if (failing_call == SYSTEM_CALL_FDOPEN) {
    return NULL;
  }
  return __real_fdopen(descriptor, mode);
}

/** {@inheritdoc} */
FILE* __wrap_fopen(const char *path, const char *mode) {
  if (given_stream != NULL) {
    FILE *stream = given_stream;
    given_stream = NULL;
    return stream;
  }
  if (failing_call == SYSTEM_CALL_FOPEN) {
    return __real_fopen(SYSTEM_WRAPPER_MISSING_PATH, mode);
  }
  return __real_fopen(path, mode);
}

/** {@inheritdoc} */
int __wrap_setvbuf(FILE *stream, char *buffer, int mode, size_t size) {
  if (failing_call == SYSTEM_CALL_SETVBUF) {
    return -1;
  }
  return __real_setvbuf(stream, buffer, mode, size);
}

/** {@inheritdoc} */
int __wrap_fflush(FILE *stream) {
  if (failing_call == SYSTEM_CALL_FFLUSH) {
    return EOF;
  }
  return __real_fflush(stream);
}

/** {@inheritdoc} */
int __wrap_dup2(int descriptor, int second_descriptor) {
  if (failing_call == SYSTEM_CALL_DUP2) {
    return -1;
  }
  return __real_dup2(descriptor, second_descriptor);
}

/**
 * Answer a question about the file that seems to come and go.
 *
 * @return int
 *   0, the flags of an open file, or -1 when it is closed: the other answer than the time before.
 */
static int flicker(void) {
  int answer = flicker_is_open ? 0 : -1;
  flicker_is_open = !flicker_is_open;
  flicker_count--;
  return answer;
}

/** {@inheritdoc} */
int __wrap_fcntl(int descriptor, int command, int number) {
  if (command == F_GETFD) {
    question_count++;
    if (flicker_count > 0 && descriptor == flicker_descriptor) {
      return flicker();
    }

    // A call with two arguments: number is not read, and 0 stands in its place for the real call.
    return __real_fcntl(descriptor, command, 0);
  }
  if (failing_call == SYSTEM_CALL_FCNTL) {
    return -1;
  }
  return __real_fcntl(descriptor, command, number);
}

/** {@inheritdoc} */
char* __wrap_getcwd(char *path, size_t size) {
  if (failing_call == SYSTEM_CALL_GETCWD) {
    return NULL;
  }
  return __real_getcwd(path, size);
}

/** {@inheritdoc} */
char* __wrap___getcwd_chk(char *path, size_t size, size_t room) {
  (void)room;
  return __wrap_getcwd(path, size);
}

/** {@inheritdoc} */
int __wrap_chdir(const char *path) {
  if (failing_call == SYSTEM_CALL_CHDIR) {
    return -1;
  }
  return __real_chdir(path);
}

/** {@inheritdoc} */
char* __wrap_mkdtemp(char *path) {
  name_count++;
  return __real_mkdtemp(path);
}

/** {@inheritdoc} */
int __wrap_mkstemp(char *path) {
  name_count++;
  return __real_mkstemp(path);
}

/** {@inheritdoc} */
long __wrap_sysconf(int name) {
  if (open_max_is_set && name == _SC_OPEN_MAX) {
    return open_max_value;
  }
  return __real_sysconf(name);
}

/** {@inheritdoc} */
void* __wrap_malloc(size_t size) {
  malloc_call_count++;
  malloc_size = size;
  if (malloc_fail_call != 0 && malloc_call_count == malloc_fail_call) {
    // Only this call fails, so what prints after it still works.
    malloc_fail_call = 0;
    return NULL;
  }
  return __real_malloc(size);
}

/** {@inheritdoc} */
int __wrap_getrlimit(int resource, struct rlimit *limits) {
  if (failing_call == SYSTEM_CALL_GETRLIMIT) {
    // Whoever doesn't look at the answer finds a limit that works, and the test notices it.
    (void)__real_getrlimit(resource, limits);
    return -1;
  }
  return __real_getrlimit(resource, limits);
}

/** {@inheritdoc} */
char* __wrap_setlocale(int category, const char *language) {
  if (failing_call == SYSTEM_CALL_SETLOCALE && language != NULL) {
    return NULL;
  }
  return __real_setlocale(category, language);
}

/** {@inheritdoc} */
int __wrap_setrlimit(int resource, const struct rlimit *limits) {
  if (failing_call == SYSTEM_CALL_SETRLIMIT) {
    errno = EPERM;
    return -1;
  }
  return __real_setrlimit(resource, limits);
}

/** {@inheritdoc} */
int __wrap_thrd_create(thrd_t *thread, thrd_start_t function, void *argument) {
  thread_call_count++;
  if (thread_fail_call != 0 && thread_call_count == thread_fail_call) {
    return thrd_error;
  }

  // It counts before the thread can begin: the last one may look at once.
  atomic_fetch_add(&thread_count, 1);
  int status = __real_thrd_create(thread, function, argument);
  if (is_thread_slow) {
    const struct timespec moment = {.tv_nsec = 2000000};
    (void)thrd_sleep(&moment, NULL); // A signal may end it early: then the test only sees less.
  }
  return status;
}

/** {@inheritdoc} */
int __wrap_thrd_join(thrd_t thread, int *result) {
  int status = __real_thrd_join(thread, result);
  return (failing_call == SYSTEM_CALL_THRD_JOIN) ? thrd_error : status;
}

/** {@inheritdoc} */
int __wrap_clock_gettime(clockid_t clock, struct timespec *now) {
  if ((planned_number == NULL && planned_flag == NULL) || clock != CLOCK_MONOTONIC) {
    return __real_clock_gettime(clock, now);
  }
  int time = next_time;
  next_time += CLOCK_STEP;
  if (time == planned_arrival && planned_number != NULL) {
    atomic_fetch_add(planned_number, 1);
  }
  if (time == planned_arrival && planned_flag != NULL) {
    atomic_store(planned_flag, true);
  }
  if (failing_call == SYSTEM_CALL_CLOCK_GETTIME) {
    return -1;
  }
  int milliseconds = CLOCK_START + time;
  *now = (struct timespec){.tv_sec = milliseconds / 1000, .tv_nsec = (milliseconds % 1000) * 1000000L};
  return 0;
}
