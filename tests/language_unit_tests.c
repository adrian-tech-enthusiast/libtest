/**
 * @file language_unit_tests.c
 * @brief The tests of setting the program to another language.
 */

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "language_unit_tests.h"

/**
 * What the lines of the two functions start with.
 */
#define ENTER "unit_test_enter_language()"
#define LEAVE "unit_test_leave_language()"

/**
 * Room for a number as a text.
 */
#define TEXT_SIZE 32

/**
 * Check one language: numbers look different in it, and as before when it ends.
 *
 * @param const char *language
 *   The language.
 * @param const char *half
 *   How it writes 0.5.
 *
 * @return int
 *   How many checks failed.
 */
static int check_language(const char *language, const char *half) {
  int status = unit_test_enter_language(language, half);
  char inside[TEXT_SIZE];
  (void)snprintf(inside, sizeof(inside), "%.1f", 0.5);
  unit_test_leave_language();
  char outside[TEXT_SIZE];
  (void)snprintf(outside, sizeof(outside), "%.1f", 0.5);
  int failure_count = unit_test_report(ENTER, status == 0, language);
  failure_count += unit_test_text(language, inside, half);
  int order = strcmp(outside, "0.5");
  return failure_count + unit_test_report(LEAVE, order == 0, language);
}

/** {@inheritdoc} */
int run_language_unit_tests(void) {
  int failure_count = check_language("C", "0.5");
  failure_count += check_language("es_ES.utf8", "0,5");

  // Its decimal sign has two bytes.
  failure_count += check_language("ps_AF.utf8", "0\xD9\xAB" "5");
  const char *name = setlocale(LC_ALL, NULL);
  int order = strcmp(name, "C");
  failure_count += unit_test_report(LEAVE, order == 0, "every part of the language is the one of the start");
  if (failure_count > 0) {
    printf("%d checks of the language failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
