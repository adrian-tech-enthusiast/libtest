#ifndef OPEN_FILES_H
#define OPEN_FILES_H

/**
 * Count the open files of the program, to show that a function leaves none open. The
 * lowest free number isn't enough for that: a file with a higher one could stay open
 * behind it.
 *
 * @return int
 *   How many there are.
 */
int count_open_files(void);

#endif // OPEN_FILES_H
