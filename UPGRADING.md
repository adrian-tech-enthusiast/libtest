# Upgrading libtest

What a program has to change for each new major version of libtest, with the newest first.

## From version 3 to version 4

Each check passes and fails as before, and prints the same line when it passes. The line of a failure
doesn't say `within 0` any more. The types say more:

| Version 3 | Version 4 |
|---|---|
| A check gives an `int`: 0, 1 or the number of its failures | It gives the number of its failures as a `size_t`. A test adds them up in a `size_t` too |
| A yes or no is an `int` | It is a `bool` of `<stdbool.h>` |
| A reader for `unit_test_damaged_texts()`, and a function for `unit_test_shared_memory()`, give 0 when all is right | They give `true` when all is right |
| A function for `unit_test_run_threads()` gives an `int`, where any number but 0 is one failure | It gives its number of failures as a `size_t`, and all of them are added up |

A reader that still gives 0 for "right" is found by the compiler, because its type is another one.
Turn its answer around with the type.

The groups of a test program have a new form:

| Version 3 | Version 4 |
|---|---|
| `int run_parser_unit_tests(void)` gives `EXIT_SUCCESS` or `EXIT_FAILURE` | `size_t run_parser_unit_tests(void)` gives the number of its failures. The lines that counted them and chose the exit code go |
| `{"the parser", run_parser_unit_tests}` | `{"the parser", run_parser_unit_tests, "build"}`: the third value is the folder in which the group gets a new one for its files. `NULL` is for a group that writes none |
| `unit_test_enter_folder("build")` before the groups, and `unit_test_leave_folder()` behind them | The third value of each group. A group can't give a folder to a group of its own |
| `unit_test_run_groups(groups, count, NULL, NULL)` | `unit_test_run_groups(groups, count)` |
| `unit_test_run_groups(groups, count, count_blocks, context)` | `unit_test_run_counted_groups(groups, count, count_blocks, context)` |

The compiler reports each of them, but for the third value: without it, a group has no folder, and
writes its files where the program is. What a test program prints changes in three places:

- **A group that fails** says how many: `failed checks: 3` stands where `a check failed` stood.
- **A group that loses a failure** fails now. Its checks printed more failures than it gave back,
  and its line says how many are missing. A group that runs groups itself gives back 1 when their
  exit code isn't `EXIT_SUCCESS`, with `failure_count += (status == EXIT_SUCCESS) ? 0 : 1;`. The
  whole run counts as one failure, so a check of the exit code would count it a second time.
- **The line `[Passed] the folder of the tests: no test has left anything there.`** is gone. The
  line of a group says when it left something in its folder.

A table of cases needs no name of its own making any more:

| Version 3 | Version 4 |
|---|---|
| `snprintf()` writes the name of a row into an array before each check | `unit_test_begin_case(name)` before the checks of a row, and `unit_test_end_case()` behind the last row. Each line starts with the name |
| `snprintf()` writes a name with a number, such as `random step 17` | `unit_test_begin_numbered_case("random step", i)` |

The library needs the atomics of C11 now, `<stdatomic.h>`, to count the failures of all threads.

The compiler reports each of these calls:

| Version 3 | Version 4 |
|---|---|
| `unit_test_open_text(text, length)`, `unit_test_stream_text(name, stream, text, length)` | without the length. With a zero byte inside: `unit_test_open_bytes()`, `unit_test_stream_bytes()` |
| `unit_test_open_pipe(text, length)` | without the length. With a zero byte inside: `unit_test_open_pipe_bytes()` |
| `unit_test_open_unfinished_pipe(text, length, &end)` | without the length |
| `unit_test_write_file(path, bytes, length)` | `unit_test_write_text(path, text)`, or `unit_test_write_bytes(path, bytes, length)`. A failure prints a line now, and counts as one |
| `unit_test_stream_holds()`, `unit_test_file_holds()` | `unit_test_has_stream_bytes()`, `unit_test_has_file_bytes()` |
| `count = unit_test_count_open_files()`, which gave -1 when nobody could count | `failure_count += unit_test_count_open_files(&count)`. The same for `unit_test_count_inherited_files()` |
| `unit_test_file_exists(path)`, which gave 1, 0 or -1 | `unit_test_find_file(path)`, which gives `UNIT_TEST_FOUND`, `UNIT_TEST_NOT_FOUND` or `UNIT_TEST_SEARCH_FAILED`. Compare it with the name that you want. `unit_test_find_status_text()` gives a sentence for each |
| `unit_test_mark_values(values, count, sizeof(double))` | `unit_test_mark_doubles(values, count)`. For any other type: `unit_test_mark_bytes(&result, sizeof(result))`, with the size of the whole memory |
| `unit_test_count_changes(values, count, sizeof(double))` | `unit_test_count_changed_doubles(values, count)`, or `unit_test_count_changed_bytes(&result, sizeof(result))`, which counts bytes. With nothing to look at, both give `SIZE_MAX`, and no longer 1. So check each array by itself: in a sum, `SIZE_MAX` and one change are 0 |
| `unit_test_measure_slopes()`, and the comparison of its slopes with a gradient | [libgradientcheck](https://github.com/adrian-tech-enthusiast/libgradientcheck), the library for it: `gradient_check_block()` for one array, or `gradient_check_list()` for all weights of a model. `GRADIENT_CHECK_FOUR_LOSSES` is the formula from here. Its limit is a part of the largest slope, and no fixed distance |
| `unit_test_wait_for(&number, 2)` with an `atomic_int` | `unit_test_has_reached(&number, 2)` with an `atomic_size_t`, or `unit_test_is_set(&flag)` with an `atomic_bool` |
| `unit_test_identicalf()` | compare each two numbers with `unit_test_is_same_numberf()` |
| `unit_test_value(name, actual, expected, 0)` | `unit_test_value(name, actual, expected)`. The same for `unit_test_valuef()`, `unit_test_valuel()` and `unit_test_array()` |
| `unit_test_value(name, actual, expected, 1e-12)` | `unit_test_close_value(name, tolerance, actual, expected)`, with `struct unit_test_tolerance tolerance = unit_test_within(1e-12)`. The same for `unit_test_close_valuef()`, `unit_test_close_valuel()` and `unit_test_close_array()` |
| `unit_test_is_close(actual, expected, 1e-12)` | `unit_test_is_close(tolerance, actual, expected)`. The same for `unit_test_is_closel()` |
| `unit_test_tolerance(expected, part)` | `unit_test_within_part(part)`, which takes the part of the expected number itself |
| `unit_test_keep_errors("build")`, a call, `unit_test_take_errors(text, sizeof(text))` and a comparison | `unit_test_error_text(name, expected, call, context)`. The file for the errors is in the folder of the program |
| `unit_test_limit_file_size(size)`, a call, and `unit_test_lift_file_limit()` | `unit_test_with_file_limit(size, call, context)` |
| `unit_test_enter_language(language, half)`, some checks, and `unit_test_leave_language()` | `unit_test_in_language(language, half, run_checks, context)`. The language from before comes back, and no longer always `"C"` |
| `unit_test_report(subject, has_passed, name)` | `unit_test_report(subject, name, has_passed)`. For a comparison, there is a function that also shows both sides: `unit_test_size()`, `unit_test_int()`, `unit_test_bool()`, `unit_test_null()` or `unit_test_text()` |

The library has several headers now. `test.h` has the comparisons and the groups, and doesn't include
the others:

| Header | What moved there |
|---|---|
| `test_float.h`, `test_long_double.h` | the functions for a `float` and a `long double` |
| `test_files.h` | streams, files, and the count of the open files |
| `test_surroundings.h` | the language, the limit for files, and the errors of a call |
| `test_arrays.h` | the marks, and the arrays that share memory |
| `test_damaged_texts.h` | the damaged copies of a text |
| `test_numbers.h` | the planned numbers |
| `test_threads.h` | the threads, and the wait for one of them |

## From version 2 to version 3

Three types have new names. A program that only hands its function over doesn't name them, so it
compiles as before:

| Version 2 | Version 3 |
|---|---|
| `unit_test_shared_runner` | `unit_test_shared_runner_function` |
| `unit_test_block_counter` | `unit_test_block_counter_function` |
| `unit_test_reader` | `unit_test_reader_function` |

## From version 1 to version 2

These calls have a new form:

| Version 1 | Version 2 |
|---|---|
| `unit_test_keep_errors("build/errors.txt")` | `unit_test_keep_errors("build")`: the folder, in which each call makes a file with a name of its own |
| `unit_test_take_errors("build/errors.txt", text, sizeof(text))` | `unit_test_take_errors(text, sizeof(text))` |
| `unit_test_capture_errors("build/errors.txt")` and `unit_test_count_captured("build/errors.txt")` | the two functions above. The length that the second one gives is the count, and the standard error is back then |

The compiler finds each of them, but for `unit_test_keep_errors()`. With the path of a file it
returns 1, and nothing is kept.

`unit_test_capture_errors()` and `unit_test_count_captured()` were plain C11. The two functions in
their place need POSIX.

Here the compiler finds nothing either, but a check that passed can fail now:

- **An array that is compared with itself:** `unit_test_array()`, `unit_test_identical()` and
  `unit_test_identicalf()` refuse it.
- **A stream of which a read or a write failed:** `unit_test_streams()` and
  `unit_test_stream_holds()` refuse it, also when what is left of it is the same.
- **`unit_test_streams()` goes back to the start itself.** Version 1 read a file from where it was.
  Leave out the `rewind()` in front of it: it forgets that a write failed.
- **A block counter that gives `SIZE_MAX`** says that it can't count, and the group fails.
- **`unit_test_damaged_texts()` refuses `NULL` as the text,** also with a length of 0. Give an empty
  text.
