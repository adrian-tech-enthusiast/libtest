/**
 * @file close_stream.h
 * @brief Close a stream of a test, also one that couldn't be opened.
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
void close_stream(FILE *stream);

#endif // CLOSE_STREAM_H
