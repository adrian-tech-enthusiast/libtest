#include <stdio.h>
#include "../include/test.h"

/** {@inheritdoc} */
FILE *unit_test_open_text(const char *text, size_t length) {
  if (text == NULL) {
    return NULL;
  }
  FILE *stream = tmpfile();
  if (stream == NULL) {
    return NULL;
  }
  size_t written_length = fwrite(text, 1, length, stream);
  // This also writes what is still in the buffer, so a full disk is noticed here.
  int status = fseek(stream, 0, SEEK_SET);
  if ((written_length != length) || (status != 0)) {
    fclose(stream);
    return NULL;
  }
  return stream;
}

/** {@inheritdoc} */
int unit_test_stream_holds(FILE *stream, const char *expected, size_t length) {
  if ((stream == NULL) || (expected == NULL)) {
    return 0;
  }
  rewind(stream);
  for (size_t i = 0; i < length; i++) {
    int character = fgetc(stream);
    // At the end of the stream it is EOF, which no byte is.
    if (character != (unsigned char)expected[i]) {
      return 0;
    }
  }
  int end = fgetc(stream);
  return (end == EOF) && (ferror(stream) == 0);
}

/** {@inheritdoc} */
int unit_test_capture_errors(const char *path) {
  if (path == NULL) {
    return 1;
  }
  const FILE *stream = freopen(path, "wb", stderr);
  return stream == NULL;
}

/** {@inheritdoc} */
long unit_test_count_captured(const char *path) {
  if (path == NULL) {
    return -1;
  }
  fflush(stderr);
  FILE *stream = fopen(path, "rb");
  if (stream == NULL) {
    return -1;
  }
  long count = 0;
  int character = fgetc(stream);
  while (character != EOF) {
    count++;
    character = fgetc(stream);
  }
  // A folder can be opened, and fails only here.
  int has_error = ferror(stream);
  fclose(stream);
  return (has_error == 0) ? count : -1;
}
