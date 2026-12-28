/**
 * @file close_stream.c
 * @brief Close a stream of a test, also one that couldn't be opened.
 */

#include <stdio.h>
#include "close_stream.h"

/** {@inheritdoc} */
void close_stream(FILE *stream) {
  if (stream != NULL) {
    fclose(stream);
  }
}
