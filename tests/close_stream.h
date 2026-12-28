/**
 * @file close_stream.h
 * @brief Close a stream of a test, also one that couldn't be opened.
 *
 * It stands in the header, because the program of the failing checks has one file only.
 */

#ifndef CLOSE_STREAM_H
#define CLOSE_STREAM_H

#include <stdio.h>

/**
 * Close a stream, or do nothing for one that couldn't be opened: its checks have failed then, and
 * the others still run.
 *
 * @param FILE *stream
 *   The stream, or NULL.
 */
static inline void close_stream(FILE *stream) {
  if (stream != NULL) {
    fclose(stream);
  }
}

#endif // CLOSE_STREAM_H
