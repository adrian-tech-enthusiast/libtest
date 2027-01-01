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
 * @file damaged_texts.c
 * @brief Give a reader every damaged copy of a text: the check unit_test_damaged_texts().
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test_damaged_texts.h"
#include "check.h"

/**
 * The most failure lines printed before their total.
 */
#define MAX_FAILURE_LINES 10

/**
 * One byte that replaces another, and how a failure names it.
 */
struct replacement {

  /**
   * The byte that takes the place of another.
   *
   * @var unsigned char byte.
   */
  unsigned char byte;

  /**
   * How a failure line names the byte.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The replacement bytes, in the order they are tried.
 */
static const struct replacement replacements[] = {
  {0, "a zero byte"},
  {'\n', "a line end"},
  {' ', "a space"},
  {'"', "a double quote"},
  {',', "a comma"},
  {'-', "a hyphen"},
  {'9', "the digit 9"},
  {255, "the byte 255"},
};

/**
 * Which damage a copy has, for its failure line.
 */
enum damage_kind {

  /**
   * The copy is a shorter beginning of the text.
   */
  DAMAGE_PREFIX,

  /**
   * One byte of the copy was replaced.
   */
  DAMAGE_REPLACEMENT,

  /**
   * One byte of the text is left out.
   */
  DAMAGE_OMISSION,

  /**
   * One byte of the text stands twice.
   */
  DAMAGE_DUPLICATION,

  /**
   * The copy is the text as it is.
   */
  DAMAGE_ORIGINAL,
};

/**
 * What is wrong with one copy.
 */
struct damage {

  /**
   * Which kind of damage it is.
   *
   * @var enum damage_kind kind.
   */
  enum damage_kind kind;

  /**
   * The length of a shorter beginning, or the place of the byte that is replaced, left
   * out or doubled.
   *
   * @var size_t place.
   */
  size_t place;

  /**
   * What takes the place of a byte that is replaced; not used by the other kinds.
   *
   * @var struct replacement replacement.
   */
  struct replacement replacement;
};

/**
 * What one run of unit_test_damaged_texts() has to give each of its helpers.
 */
struct damaged_run {

  /**
   * The name printed before each failure line.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text that is damaged.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many bytes the text has.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The function that takes a text, or refuses it as it should.
   *
   * @var unit_test_reader_function reader.
   */
  unit_test_reader_function reader;

  /**
   * What the reader gets on every call.
   *
   * @var void *context.
   */
  void *context;

  /**
   * How many checks have failed.
   *
   * @var size_t failure_count.
   */
  size_t failure_count;
};

/**
 * Print the failure of one copy.
 *
 * @param const char *name
 *   The name printed before the line.
 * @param const struct damage *damage
 *   What is wrong with the copy.
 */
static void print_failure(const char *name, const struct damage *damage) {
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  switch (damage->kind) {
    case DAMAGE_PREFIX:
      printf("[Failed] %s%s%s: cut to a length of %zu.\n", start->case_name, start->case_end, name, damage->place);
      break;
    case DAMAGE_REPLACEMENT:
      printf("[Failed] %s%s%s: byte %zu replaced by %s.\n", start->case_name, start->case_end, name, damage->place, damage->replacement.name);
      break;
    case DAMAGE_OMISSION:
      printf("[Failed] %s%s%s: byte %zu left out.\n", start->case_name, start->case_end, name, damage->place);
      break;
    case DAMAGE_DUPLICATION:
      printf("[Failed] %s%s%s: byte %zu twice.\n", start->case_name, start->case_end, name, damage->place);
      break;
    case DAMAGE_ORIGINAL:
    default:
      printf("[Failed] %s%s%s: the text as it is.\n", start->case_name, start->case_end, name);
      break;
  }
}

/**
 * Find how long a copy is.
 *
 * @param const struct damaged_run *run
 *   The run.
 * @param const struct damage *damage
 *   What is wrong with the copy.
 *
 * @return size_t
 *   Its length in bytes.
 */
static size_t find_copy_length(const struct damaged_run *run, const struct damage *damage) {
  switch (damage->kind) {
    case DAMAGE_PREFIX:
      return damage->place;
    case DAMAGE_OMISSION:
      return run->length - 1;
    case DAMAGE_DUPLICATION:
      return run->length + 1;
    case DAMAGE_REPLACEMENT:
    case DAMAGE_ORIGINAL:
    default:
      return run->length;
  }
}

/**
 * Write a copy of the text with its damage.
 *
 * @param char *copy
 *   Receives the copy: a block of the length that find_copy_length() gives.
 * @param const struct damaged_run *run
 *   The run.
 * @param const struct damage *damage
 *   What is wrong with the copy.
 */
static void write_copy(char *copy, const struct damaged_run *run, const struct damage *damage) {
  const char *text = run->text;
  size_t place = damage->place;
  switch (damage->kind) {
    case DAMAGE_PREFIX:
      memcpy(copy, text, place);
      break;
    case DAMAGE_REPLACEMENT:
      memcpy(copy, text, run->length);
      copy[place] = (char)damage->replacement.byte;
      break;
    case DAMAGE_OMISSION:
      memcpy(copy, text, place);
      memcpy(&copy[place], &text[place + 1], run->length - place - 1);
      break;
    case DAMAGE_DUPLICATION:
      memcpy(copy, text, place + 1);
      memcpy(&copy[place + 1], &text[place], run->length - place);
      break;
    case DAMAGE_ORIGINAL:
    default:
      memcpy(copy, text, run->length);
      break;
  }
}

/**
 * Count a copy that the reader did wrong with, and print its line while there are few.
 *
 * @param struct damaged_run *run
 *   The run.
 * @param const struct damage *damage
 *   What is wrong with the copy.
 */
static void count_failure(struct damaged_run *run, const struct damage *damage) {
  if (run->failure_count < MAX_FAILURE_LINES) {
    print_failure(run->name, damage);
    (void)unit_test_internal_fail(); // It counts the line. The run counts the copy below.
  }
  run->failure_count++;
}

/**
 * Give one copy to the reader, in a block of exactly its length.
 *
 * @param struct damaged_run *run
 *   The run.
 * @param const struct damage *damage
 *   What is wrong with the copy.
 *
 * @return size_t
 *   0 when the copy was given, also when the reader did wrong with it. 1 when there was no
 *   memory for it, which counts as a failure too.
 */
static size_t check_copy(struct damaged_run *run, const struct damage *damage) {
  size_t length = find_copy_length(run, damage);
  char *copy = malloc(length);
  if (copy == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: no memory for a damaged copy.\n", start->case_name, start->case_end, run->name);
    run->failure_count++;
    return unit_test_internal_fail();
  }
  write_copy(copy, run, damage);
  bool is_right = run->reader(copy, length, run->context);
  free(copy);
  if (!is_right) {
    count_failure(run, damage);
  }
  return 0;
}

/**
 * Give a copy with the same kind of damage at each place of the text.
 *
 * @param struct damaged_run *run
 *   The run.
 * @param enum damage_kind kind
 *   A kind that needs nothing but its place.
 *
 * @return int
 *   0 when every copy was given; 1 when there was no memory for one.
 */
static int check_each_place(struct damaged_run *run, enum damage_kind kind) {
  for (size_t place = 0; place < run->length; place++) {
    const struct damage damage = {.kind = kind, .place = place};
    if (check_copy(run, &damage) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Give the copies in which the byte at one place is replaced, once by each of the others.
 *
 * @param struct damaged_run *run
 *   The run.
 * @param size_t place
 *   The place of the byte.
 *
 * @return int
 *   0 when every copy was given; 1 when there was no memory for one.
 */
static int check_replacements_at(struct damaged_run *run, size_t place) {
  for (size_t i = 0; i < sizeof(replacements) / sizeof(replacements[0]); i++) {
    // A byte is not replaced by itself.
    if (replacements[i].byte == (unsigned char)run->text[place]) {
      continue;
    }
    const struct damage damage = {.kind = DAMAGE_REPLACEMENT, .place = place, .replacement = replacements[i]};
    if (check_copy(run, &damage) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Give the copies with a replaced byte, for each place of the text.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   0 when every copy was given; 1 when there was no memory for one.
 */
static int check_replacements(struct damaged_run *run) {
  for (size_t place = 0; place < run->length; place++) {
    if (check_replacements_at(run, place) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Give every damaged copy to the reader, and then the text as it is.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return size_t
 *   0 when every copy was given; 1 when there was no memory for one, and those behind it
 *   weren't tried.
 */
static size_t check_every_copy(struct damaged_run *run) {
  if (check_each_place(run, DAMAGE_PREFIX) != 0 || check_replacements(run) != 0) {
    return 1;
  }
  if (check_each_place(run, DAMAGE_OMISSION) != 0 || check_each_place(run, DAMAGE_DUPLICATION) != 0) {
    return 1;
  }
  const struct damage none = {.kind = DAMAGE_ORIGINAL};
  return check_copy(run, &none);
}

/** {@inheritdoc} */
size_t unit_test_damaged_texts(const char *name, const char *text, size_t length, unit_test_reader_function reader, void *context) {
  if (name == NULL || text == NULL || reader == NULL) {
    return unit_test_internal_fail_with("unit_test_damaged_texts(): a pointer is NULL");
  }
  struct damaged_run run = {.name = name, .text = text, .length = length, .reader = reader, .context = context};

  // A copy without memory is counted as a failure, so the count says everything.
  (void)check_every_copy(&run);
  if (run.failure_count == 0) {
    return unit_test_internal_pass(name);
  }
  if (run.failure_count > MAX_FAILURE_LINES) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: %zu failures in all.\n", start->case_name, start->case_end, name, run.failure_count);
    unit_test_internal_write_out();
  }
  return run.failure_count;
}
