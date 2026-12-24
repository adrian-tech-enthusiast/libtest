/**
 * @file text.h
 * @brief How the line of a failure shows a text and a byte.
 */
#ifndef TEXT_H
#define TEXT_H

/**
 * Print one byte: a printable one of ASCII as it is, and every other one as its two
 * hexadecimal digits, such as <0a>.
 *
 * @param unsigned char byte
 *   The byte.
 */
void unit_test_print_byte(unsigned char byte);

#endif // TEXT_H
