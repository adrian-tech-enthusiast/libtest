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
