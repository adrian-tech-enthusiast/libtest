#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"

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
  {255, "the byte 255"}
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
  DAMAGE_ORIGINAL
};

/**
 * What one run of unit_test_damaged_texts() has to give each of its helpers.
 */
struct damaged_run {

  /**
   * The name printed before each failure line.
   *
   * @var const char *label.
   */
  const char *label;

  /**
   * The text that is damaged; may be NULL when length is 0.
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
   * @var unit_test_reader reader.
   */
  unit_test_reader reader;

  /**
   * What the reader gets on every call.
   *
   * @var void *context.
   */
  void *context;

  /**
   * How many failure lines have been printed.
   *
   * @var int printed.
   */
  int printed;

  /**
   * How many checks have failed.
   *
   * @var int failures.
   */
  int failures;
};

/**
 * Print the failure of one damaged copy.
 *
 * @param const char *label
 *   The name printed before the line.
 * @param enum damage_kind kind
 *   Which damage the copy has.
 * @param size_t place
 *   The length of a shorter beginning, or the place of the byte that was
 *   replaced, left out or doubled.
 * @param const char *replacement_name
 *   How a replacement names its byte; NULL for the other kinds.
 */
static void print_failure(const char *label, enum damage_kind kind, size_t place, const char *replacement_name) {
  if (kind == DAMAGE_PREFIX) {
    printf("[Failed] %s: cut to a length of %zu.\n", label, place);
  } else if (kind == DAMAGE_REPLACEMENT) {
    printf("[Failed] %s: byte %zu replaced by %s.\n", label, place, replacement_name);
  } else if (kind == DAMAGE_OMISSION) {
    printf("[Failed] %s: byte %zu left out.\n", label, place);
  } else if (kind == DAMAGE_DUPLICATION) {
    printf("[Failed] %s: byte %zu twice.\n", label, place);
  } else {
    printf("[Failed] %s: the text as it is.\n", label);
  }
}

/**
 * Print that a copy could not be made.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   Always 1, so a helper can return it.
 */
static int report_no_memory(struct damaged_run *run) {
  printf("[Failed] %s: no memory for a damaged copy.\n", run->label);
  return 1;
}

/**
 * Give one copy to the reader, print its failure when it has one and lines
 * remain, and count it.
 *
 * @param struct damaged_run *run
 *   The run.
 * @param const char *copy
 *   The damaged copy, in a block of exactly length bytes.
 * @param size_t length
 *   How many bytes the copy has.
 * @param enum damage_kind kind
 *   Which damage the copy has.
 * @param size_t place
 *   The length of a shorter beginning, or the place of the byte that was
 *   replaced, left out or doubled.
 * @param const char *replacement_name
 *   How a replacement names its byte; NULL for the other kinds.
 */
static void check_copy(struct damaged_run *run, const char *copy, size_t length, enum damage_kind kind, size_t place, const char *replacement_name) {
  // Any return but 0 is a failed check.
  int status = run->reader(copy, length, run->context);
  if (status == 0) {
    return;
  }
  run->failures++;
  if (run->printed < MAX_FAILURE_LINES) {
    print_failure(run->label, kind, place, replacement_name);
    run->printed++;
  }
}

/**
 * Give every shorter beginning to the reader.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   0 when every beginning was given; 1 when a copy could not be made.
 */
static int check_prefixes(struct damaged_run *run) {
  for (size_t cut_length = 0; cut_length < run->length; cut_length++) {
    // Each beginning has its own block of exactly its length.
    char *copy = malloc(cut_length);
    if (copy == NULL) {
      return report_no_memory(run);
    }
    memcpy(copy, run->text, cut_length);
    check_copy(run, copy, cut_length, DAMAGE_PREFIX, cut_length, NULL);
    free(copy);
  }
  return 0;
}

/**
 * Give every replacement of one byte at a time to the reader.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   0 when every replacement was given; 1 when a copy could not be made.
 */
static int check_replacements(struct damaged_run *run) {
  for (size_t index = 0; index < run->length; index++) {
    for (size_t replacement_index = 0; replacement_index < sizeof(replacements) / sizeof(replacements[0]); replacement_index++) {
      const struct replacement *replacement = &replacements[replacement_index];
      // A byte is not replaced by itself.
      if (replacement->byte == (unsigned char)run->text[index]) {
        continue;
      }
      char *copy = malloc(run->length);
      if (copy == NULL) {
        return report_no_memory(run);
      }
      memcpy(copy, run->text, run->length);
      copy[index] = (char)replacement->byte;
      check_copy(run, copy, run->length, DAMAGE_REPLACEMENT, index, replacement->name);
      free(copy);
    }
  }
  return 0;
}

/**
 * Give every copy with one byte left out to the reader.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   0 when every omission was given; 1 when a copy could not be made.
 */
static int check_omissions(struct damaged_run *run) {
  for (size_t index = 0; index < run->length; index++) {
    size_t copy_length = run->length - 1;
    char *copy = malloc(copy_length);
    if (copy == NULL) {
      return report_no_memory(run);
    }
    memcpy(copy, run->text, index);
    memcpy(copy + index, run->text + index + 1, run->length - index - 1);
    check_copy(run, copy, copy_length, DAMAGE_OMISSION, index, NULL);
    free(copy);
  }
  return 0;
}

/**
 * Give every copy with one byte twice to the reader.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   0 when every duplication was given; 1 when a copy could not be made.
 */
static int check_duplications(struct damaged_run *run) {
  for (size_t index = 0; index < run->length; index++) {
    size_t copy_length = run->length + 1;
    char *copy = malloc(copy_length);
    if (copy == NULL) {
      return report_no_memory(run);
    }
    memcpy(copy, run->text, index);
    copy[index] = run->text[index];
    memcpy(copy + index + 1, run->text + index, run->length - index);
    check_copy(run, copy, copy_length, DAMAGE_DUPLICATION, index, NULL);
    free(copy);
  }
  return 0;
}

/**
 * Give the text as it is to the reader, in a copy of its own.
 *
 * @param struct damaged_run *run
 *   The run.
 *
 * @return int
 *   0 when the text was given; 1 when the copy could not be made.
 */
static int check_original(struct damaged_run *run) {
  char *copy = malloc(run->length);
  if (copy == NULL) {
    return report_no_memory(run);
  }

  // memcpy() may not get a NULL, not even for 0 bytes.
  const char *source = (run->text == NULL) ? "" : run->text;
  memcpy(copy, source, run->length);
  check_copy(run, copy, run->length, DAMAGE_ORIGINAL, 0, NULL);
  free(copy);
  return 0;
}

/** {@inheritdoc} */
int unit_test_damaged_texts(const char *label, const char *text, size_t length, unit_test_reader reader, void *context) {
  int has_text = (text != NULL) || (length == 0);
  if ((label == NULL) || (reader == NULL) || (has_text == 0)) {
    printf("[Failed] unit_test_damaged_texts(): a pointer is NULL.\n");
    return 1;
  }
  struct damaged_run run = {.label = label, .text = text, .length = length, .reader = reader, .context = context};
  int status = check_prefixes(&run);
  if (status != 0) {
    return 1;
  }
  status = check_replacements(&run);
  if (status != 0) {
    return 1;
  }
  status = check_omissions(&run);
  if (status != 0) {
    return 1;
  }
  status = check_duplications(&run);
  if (status != 0) {
    return 1;
  }
  status = check_original(&run);
  if (status != 0) {
    return 1;
  }
  if (run.failures > MAX_FAILURE_LINES) {
    printf("[Failed] %s: %d failures in all.\n", label, run.failures);
  }
  if (run.failures == 0) {
    printf("[Passed] %s.\n", label);
    return 0;
  }
  return run.failures;
}
