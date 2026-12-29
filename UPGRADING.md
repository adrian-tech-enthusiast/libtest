# Upgrading libtest

What a program has to change for each new major version of libtest, with the newest first.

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
