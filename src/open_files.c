/**
 * @file open_files.c
 * @brief Count the open files of the process. group.c asks before and after each group.
 */

/**
 * C11 has no number for an open file and no way to ask the limit of them, so this
 * file asks for POSIX: poll() and sysconf().
 */
#define _POSIX_C_SOURCE 200809L

#include <poll.h>
#include <stddef.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * The largest number of file numbers to ask about, however large the limit of
 * the system is.
 */
#define MAX_DESCRIPTOR_LIMIT 65536

/**
 * How many file numbers one call asks about at most.
 */
#define NUMBERS_PER_CALL 256

/**
 * How often the files are counted at most, until a count gives the same number as the
 * one before it.
 */
#define MAX_COUNTS 10

/**
 * Find how many file numbers are asked about.
 *
 * @return size_t
 *   The limit of the system, at most MAX_DESCRIPTOR_LIMIT; 0 when it can't be found out.
 */
static size_t find_descriptor_limit(void) {
  long limit = sysconf(_SC_OPEN_MAX);
  if (limit < 0) {
    return 0;
  }
  return (limit > MAX_DESCRIPTOR_LIMIT) ? MAX_DESCRIPTOR_LIMIT : (size_t)limit;
}

/**
 * Ask about some file numbers in one call.
 *
 * @param size_t first
 *   The first number.
 * @param size_t number_count
 *   How many numbers there are, at most NUMBERS_PER_CALL.
 *
 * @return int
 *   How many of them belong to an open file; -1 when poll() fails.
 */
static int count_in_call(size_t first, size_t number_count) {
  struct pollfd numbers[NUMBERS_PER_CALL];
  for (size_t i = 0; i < number_count; i++) {
    numbers[i] = (struct pollfd){.fd = (int)(first + i)};
  }
  // It asks for no event and waits for none. Every number without an open file gets
  // POLLNVAL all the same.
  if (poll(numbers, number_count, 0) == -1) {
    return -1;
  }
  int open_count = 0;
  for (size_t i = 0; i < number_count; i++) {
    if ((numbers[i].revents & POLLNVAL) == 0) {
      open_count++;
    }
  }
  return open_count;
}

/**
 * Ask about each file number once.
 *
 * @param size_t limit
 *   The first number that isn't asked about.
 *
 * @return int
 *   How many of them belong to an open file; -1 when it can't be found out.
 */
static int count_once(size_t limit) {
  int count = 0;
  for (size_t first = 0; first < limit; first += NUMBERS_PER_CALL) {
    // Linux refuses a call with more numbers than the limit, so the last one is shorter.
    size_t left_count = limit - first;
    size_t number_count = (left_count < NUMBERS_PER_CALL) ? left_count : NUMBERS_PER_CALL;
    int open_count = count_in_call(first, number_count);
    if (open_count == -1) {
      return -1;
    }
    count += open_count;
  }
  return count;
}

/** {@inheritdoc} */
int unit_test_count_open_files(void) {
  size_t limit = find_descriptor_limit();
  if (limit == 0) {
    return -1;
  }
  // Another thread can have a file open for a moment. AddressSanitizer has such a thread
  // when it watches a memory limit. So a number holds only when the next count gives it too.
  int count = count_once(limit);
  for (int i = 1; i < MAX_COUNTS; i++) {
    int next_count = count_once(limit);
    if (next_count == count) {
      return count;
    }
    count = next_count;
  }
  return -1;
}
