/**
 * @file kept_output.c
 * @brief Keep what a call prints, to compare a line that has a new name in each run.
 */

/**
 * C11 has no way back to the standard output, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>
#include "kept_output.h"

/** {@inheritdoc} */
void kept_output_start(struct kept_output *output) {
  *output = (struct kept_output){.file = tmpfile(), .real_output = -1};
  if (output->file == NULL) {
    return;
  }

  // What still waits in the buffer belongs to the checks before.
  fflush(stdout);
  output->real_output = dup(STDOUT_FILENO);
  int file_number = fileno(output->file);
  dup2(file_number, STDOUT_FILENO);
}

/** {@inheritdoc} */
void kept_output_end(struct kept_output *output, char *text, size_t size) {
  text[0] = '\0';
  if (output->file == NULL) {
    return;
  }
  fflush(stdout);
  dup2(output->real_output, STDOUT_FILENO);
  close(output->real_output);
  int seek_status = fseek(output->file, 0, SEEK_SET);
  if (seek_status == 0) {
    size_t length = fread(text, 1, size - 1, output->file);
    text[length] = '\0';
  }
  fclose(output->file);
}
