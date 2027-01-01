# libtest

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libtest/actions/workflows/unit-tests.yml) |

A C library of helpers for tests: compare numbers, texts and streams, give a test the streams and
files it needs, and report each check. A comparison that can't show anything fails, so no check
passes by accident.

## Features

- **One line for each check,** such as `[Passed] mean(): three prices.` A failure also says what
  came out and what is expected. A number has enough digits there to tell any two apart.
- **The rows of a table:** a case gives its name to the line of each check in it, so a failure says
  which row it was, and no test builds the name of a row itself.
- **Numbers with a tolerance:** a distance, or a part of the expected number. A difference as large
  as the tolerance passes. The tolerance has a type of its own, so it can't change places with a
  number.
- **Arrays:** a failure names the first number that differs.
- **The same bits:** for code that has to give the same result in every run.
- **Nothing passes by accident:** "not a number" passes only where you expect it. A tolerance that
  is negative or infinite, a missing array, an array without numbers and an array that is compared
  with itself all fail. So does a stream of which a write was lost.
- **Nothing is lost in a crash:** each line is written out at once, also when the output goes
  through a pipe.
- **Streams to test with:** a file that holds a text, a pipe that can't go back, a pipe whose read
  fails after its text, a disk that is full, and one that fills up in the middle of a file.
- **The message of one call:** a test can read what a single call writes to the standard error.
- **A folder for each group of tests:** two runs at the same time don't disturb each other, and a
  group that leaves a file behind fails.
- **Planned numbers** in the place of a random generator.
- **The groups of a test program:** one call runs them all, and names each one that fails, loses
  the failure of a check, leaves a block of memory behind, leaves a file open, or ends within a
  case.
- **Every damaged copy of a text** for a function that reads one: cut short at each place, and with
  each byte changed, left out or doubled.
- **Arrays that share memory:** a function has to refuse a call that would write a result over a
  number it still needs. One check tries each two arrays of a call in every way that matters.
- **Marked arrays:** a test sees whether a refused call has written anything.
- **The slopes for a gradient:** measured from four losses for each value, so a test can compare
  them with what a backward pass has calculated.
- **Threads that begin together:** a function runs on up to 64 threads at once, and the test learns
  how many of them failed.
- **A wait with an end:** a test waits for another thread, and fails when that never comes, in the
  place of hanging.
- **Another language:** a test sees whether a number is still written and read right where 0.5 is
  `0,5`. A machine without the language is a failure, and not a test that is left out.
- **No dependencies:** C11 and its standard library, but for the 17 functions under
  [Requirements](#requirements). It needs no framework, and only two checks take memory, which they
  free before they return: the damaged copies, and the arrays that share memory.

## Requirements

You need a C compiler, such as `gcc` or `clang`, with the atomics of C11, `<stdatomic.h>`. A
compiler may leave them out, and the library counts the failures of all threads with them.
Seventeen functions need more:

- `unit_test_open_pipe()`, `unit_test_open_pipe_bytes()`, `unit_test_open_unfinished_pipe()`,
  `unit_test_error_text()`,
  `unit_test_find_file()`, `unit_test_with_file_limit()`, `unit_test_count_open_files()`,
  `unit_test_count_inherited_files()`, `unit_test_run_groups()` and
  `unit_test_run_counted_groups()` need POSIX.
- `unit_test_open_full_disk()` needs Linux.
- `unit_test_open_nearly_full_disk()` needs Linux with glibc, its usual C library.
- `unit_test_run_threads()` needs the threads of C11, `<threads.h>`.
- `unit_test_has_reached()` and `unit_test_is_set()` need these threads and POSIX.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libtest/releases). These commands install
version 4.0.0:

1. Download the library and its headers:

   ```bash
   VERSION=v4.0.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libtest/releases/download/$VERSION/libtest.so.4 -o /usr/local/lib/libtest.so.4
   sudo ln -sf libtest.so.4 /usr/local/lib/libtest.so
   for header in test test_arrays test_damaged_texts test_files test_float test_long_double test_numbers test_status_codes test_surroundings test_threads; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libtest/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libtest.so
   ```

To put the library into your test program instead, link `libtest.a` from the same release. To build
the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example: test a function

Each check gives the number of its failures: 0 when it passed, and 1 when it failed. Add them up,
and let the program say whether anything failed:

```c
#include <math.h>
#include <stdlib.h>
#include <test.h>

/** The function to test. */
static double mean(const double *numbers, size_t count) {
  double sum = 0;
  for (size_t i = 0; i < count; i++) {
    sum += numbers[i];
  }
  return sum / (double)count;
}

int main(void) {
  const double prices[] = {1.25, 2.5, 5.25};
  double result = mean(prices, 3);
  size_t failures = unit_test_value("mean(): three prices", result, 3);

  const double tenths[] = {0.1, 0.2, 0.3};
  result = mean(tenths, 3);
  struct unit_test_tolerance tolerance = unit_test_within(1e-15);
  failures += unit_test_close_value("mean(): numbers that a double has to round", tolerance, result, 0.2);

  // Without numbers there is no mean, and "not a number" is what it has to say.
  result = mean(prices, 0);
  failures += unit_test_value("mean(): no numbers", result, NAN);

  if (failures > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

It prints:

```text
[Passed] mean(): three prices.
[Passed] mean(): numbers that a double has to round.
[Passed] mean(): no numbers.
```

When `mean()` forgets the last number, the first line is this one:

```text
[Failed] mean(): three prices: it is 1.25, and 3 is expected.
```

- **Add up every result.** One that is left out is lost: the line says `[Failed]`, and the program
  passes. `clang-tidy` finds such a call with its check `bugprone-unused-return-value`, when the
  option `CheckedFunctions` of the check is `^unit_test_`.
- **A test that expects a `false`** from `unit_test_has_file_bytes()` or
  `unit_test_has_stream_bytes()` asks first whether the file or the stream is there. One that is
  missing gives a `false` too.

### Example: test the rows of a table

A table has one row for each input, and the same checks for every row. `unit_test_begin_case()`
takes the name of the row, and each line of a check starts with it from then on:

```c
#include <stdlib.h>
#include <string.h>
#include <test.h>

/** A row: a cell of a CSV file, and how long it is. */
struct cell_case {
  const char *name;
  const char *cell;
  size_t length;
};

int main(void) {
  const struct cell_case cases[] = {
    {"an empty cell", "", 0},
    {"a quoted cell", "\"a;b\"", 5},
  };
  size_t failures = 0;
  for (size_t i = 0; i < 2; i++) {
    unit_test_begin_case(cases[i].name);
    size_t length = strlen(cases[i].cell);
    failures += unit_test_size("the length", length, cases[i].length);
    failures += unit_test_bool("it is empty", length == 0, cases[i].length == 0);
  }
  unit_test_end_case();

  if (failures > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

It prints:

```text
[Passed] an empty cell: the length.
[Passed] an empty cell: it is empty.
[Passed] a quoted cell: the length.
[Passed] a quoted cell: it is empty.
```

- **A case lasts until the next one begins,** or until `unit_test_end_case()`. A group that ends
  within a case fails, so the name of a row never stands before the checks of another group.
- **A row with a number** begins with `unit_test_begin_numbered_case("random step", i)`. Its lines
  start with `random step 17: `.
- **The name has to stay where it is** until the case ends. The library keeps the pointer, and
  makes no copy.
- **A case is for the whole program.** A check of another thread has its name too, and no thread
  begins or ends a case while others run.
- **A case without a name fails each check in it,** also one that would pass.

### Example: test a function that reads and writes

`write_total()` stands for a function of yours. The test gives it a file and a pipe, reads what it
wrote, and then lets the disk be full:

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include <test_files.h>

/** The function to test: it adds up the digits that it reads. */
static int write_total(FILE *input, FILE *output) {
  int total = 0;
  for (int digit = fgetc(input); digit != EOF; digit = fgetc(input)) {
    total += digit - '0';
  }
  fprintf(output, "%d\n", total);
  return (fflush(output) == 0) ? 0 : 1;
}

/** Read a file and a pipe, and compare what was written. It gives how many checks failed. */
static size_t check_totals(void) {
  FILE *input = unit_test_open_text("1234");
  FILE *pipe_input = unit_test_open_pipe("55");
  FILE *output = unit_test_open_text("");
  if (input == NULL || pipe_input == NULL || output == NULL) {
    return unit_test_report("write_total()", "the streams for the test can be made", false);
  }
  int file_status = write_total(input, output);
  int pipe_status = write_total(pipe_input, output);
  bool are_read = file_status == 0 && pipe_status == 0;
  size_t failures = unit_test_report("write_total()", "a file and a pipe can be read", are_read);
  failures += unit_test_stream_text("write_total(): totals", output, "10\n10\n");
  fclose(input);
  fclose(pipe_input);
  fclose(output);
  return failures;
}

/** Let the disk be full. It gives how many checks failed. */
static size_t check_full_disk(void) {
  FILE *input = unit_test_open_text("1234");
  FILE *full_disk = unit_test_open_full_disk();
  if (input == NULL || full_disk == NULL) {
    return unit_test_report("write_total()", "the streams for the test can be made", false);
  }
  int status = write_total(input, full_disk);
  size_t failures = unit_test_int("write_total(): a full disk is noticed", status, 1);
  fclose(input);
  fclose(full_disk);
  return failures;
}

int main(void) {
  size_t failures = check_totals();
  failures += check_full_disk();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] write_total(): a file and a pipe can be read.
[Passed] write_total(): totals.
[Passed] write_total(): a full disk is noticed.
```

If the second total was wrong, the line would show both texts, as `unit_test_text()` does:

```text
[Failed] write_total(): totals: at index 3, it is "10<0a>55<0a>", and "10<0a>10<0a>" is expected.
```

- **The comparison goes back to the start itself,** and refuses a stream of which a write was lost.
- **A test that goes back itself calls `fseek()`.** `rewind()` forgets that a write failed.

### Example: a disk that fills up in the middle of a table

A function that writes a header and then rows can fail at each of them, and has to look at every
result. `unit_test_open_nearly_full_disk()` gives a disk that takes some bytes and then fails. This
test tries it with every number of bytes that is too small for the table:

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include <test_files.h>

/** The function to test: a header, and one row for each price. */
static int write_prices(FILE *output, const double *prices, size_t count) {
  if (fputs("price\n", output) == EOF) {
    return 1;
  }
  for (size_t i = 0; i < count; i++) {
    if (fprintf(output, "%.2f\n", prices[i]) < 0) {
      return 1;
    }
  }
  return 0;
}

int main(void) {
  const double prices[] = {1.25, 2.5};

  // The header has 6 bytes, and each of the two rows 5.
  size_t table_size = 16;
  size_t noticed_count = 0;
  for (size_t room = 0; room < table_size; room++) {
    char buffer[64];
    FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), room);
    if (disk == NULL) {
      printf("The disk for the test can't be made.\n");
      return EXIT_FAILURE;
    }
    int status = write_prices(disk, prices, 2);
    noticed_count += (status == 1) ? 1 : 0;
    fclose(disk);
  }
  bool are_noticed = (noticed_count == table_size);
  size_t failures = unit_test_report("write_prices()", "a disk that is full at any byte", are_noticed);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] write_prices(): a disk that is full at any byte.
```

- **With room for 6 bytes, the header fits,** and the first row fails. When the function doesn't
  look at the result of a row, the test fails.
- **The buffer has to be larger than the room.** Nothing reaches the disk, so `fflush()` and
  `fclose()` fail too, also with room for the whole table.

### Example: test the message of a refusal

Many refusals have the same result, and only the message tells them apart. `unit_test_error_text()`
makes the call that you test, and compares what it wrote to the standard error:

```c
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include <test_surroundings.h>

/** The function to test: it refuses a price below 0. */
static int check_price(double price) {
  if (price < 0) {
    fprintf(stderr, "Error: the price %.2f is below 0.\n", price);
    return 1;
  }
  return 0;
}

/** A call of it, and its result. */
struct price_call {
  double price;
  int status;
};

static void call_check_price(void *context) {
  struct price_call *call = context;
  call->status = check_price(call->price);
}

int main(void) {
  struct price_call low = {.price = -2.5};
  size_t failures = unit_test_error_text("the message names the price", "Error: the price -2.50 is below 0.\n", call_check_price, &low);
  failures += unit_test_int("a price below 0 is refused", low.status, 1);

  struct price_call good = {.price = 2.5};
  failures += unit_test_error_text("a good price gives no message", "", call_check_price, &good);
  failures += unit_test_int("a good price is taken", good.status, 0);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] the message names the price.
[Passed] a price below 0 is refused.
[Passed] a good price gives no message.
[Passed] a good price is taken.
```

- **The errors go to a file in between,** such as `errors-a1b2c3` in the folder of the program. It
  is removed afterwards.
- **When the program crashes in between,** the file stays, with everything that was written to it.
- **The call makes no check.** It writes its results into the context, and the test looks at them
  behind it.

### Example: compare a text

`unit_test_text()` compares the text that you got with the one that you expect, and shows both when
they differ:

```c
#include <stdio.h>
#include <stdlib.h>
#include <test.h>

int main(void) {
  char header[50];
  snprintf(header, sizeof(header), "%s;%s\n", "id", "price");
  size_t failures = unit_test_text("the header of the table", header, "id;price\n");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] the header of the table.
```

With a comma in the place of the semicolon, the line shows where the first difference is:

```text
[Failed] the header of the table: at index 2, it is "id,price<0a>", and "id;price<0a>" is expected.
```

- **A byte that isn't printable ASCII** is shown as its two hexadecimal digits: `<0a>` is a line
  feed.
- **When one text is longer than 60 bytes,** both start 20 bytes before the difference and show 60
  at most.
- **NULL is a text of its own here:** the check passes when both are NULL, and the line shows it
  without quotes.

### Example: compare two streams

`unit_test_streams()` reads two streams from their start to their ends, and passes when they hold
the same bytes:

```c
#include <stdio.h>
#include <stdlib.h>
#include <test_files.h>

/** The function to test: it writes the numbers from 1 to a last one. */
static void write_numbers(FILE *file, int last) {
  for (int i = 1; i <= last; i++) {
    fprintf(file, "%d\n", i);
  }
}

int main(void) {
  FILE *first = tmpfile();
  FILE *second = tmpfile();
  if (first == NULL || second == NULL) {
    return EXIT_FAILURE;
  }
  write_numbers(first, 3);
  write_numbers(second, 3);
  size_t failures = unit_test_streams("two runs write the same", first, second);
  fclose(first);
  fclose(second);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] two runs write the same.
```

If the second run stopped at 2, the line would show where:

```text
[Failed] two runs write the same: at index 4, the first stream has "3", and the second ends.
```

Two streams with nothing to read are a failure too: a test that wrote nothing would pass otherwise.

### Example: run the groups of a test program

`unit_test_run_groups()` runs one group of tests after the other, and prints a line for each. A
group gives the number of its failures. `unit_test_run_counted_groups()` also takes a function that
counts the blocks of memory in use, and so finds the group that leaves one behind:

```c
#include <stdlib.h>
#include <test.h>

/** The program counts its own blocks here. A counter of liballocator does it for you. */
static size_t used_blocks = 0;

static size_t count_blocks(const void *context) {
  const size_t *block_count = context;
  return *block_count;
}

static size_t run_sum_unit_tests(void) {
  return unit_test_int("2 + 2", 2 + 2, 4);
}

static size_t run_list_unit_tests(void) {
  used_blocks++; // It takes a block, and forgets to free it.
  return unit_test_size("list_create(): a new list", used_blocks, 1);
}

int main(void) {
  static const struct unit_test_group groups[] = {
    {"the sums", run_sum_unit_tests, NULL},
    {"the lists", run_list_unit_tests, NULL},
  };
  int status = unit_test_run_counted_groups(groups, 2, count_blocks, &used_blocks);

  // A real test program returns this status. Here, it has to be a failure.
  return (status == EXIT_FAILURE) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] 2 + 2.
[Passed] the sums: every check passed; blocks left: 0.
[Passed] list_create(): a new list.
[Failed] the lists: every check passed; blocks left: 1.
```

- **All groups run,** also after one that fails. The blocks and files that it leaves don't count for
  the others.
- **A failure can't get lost.** A group that gives fewer failures than its checks printed fails, as
  with a `=` in the place of a `+=`:

  ```text
  [Failed] the lists: failed checks: 2; failures that it didn't give back: 1.
  ```

- **The third value of a group is the parent of its folder.** With `"build"`, the group gets a new
  folder such as `build/tests-a1b2c3`, and the program is in it while the group runs. So two runs at
  the same time don't disturb each other's files. A group that leaves something there fails, and the
  folder stays. `NULL` is for a group that writes no files.
- **With [liballocator](https://github.com/adrian-tech-enthusiast/liballocator) 3.0.0 or later,**
  you need no function of your own. Install the counter of the program before its first block, and
  give it to the groups:

  ```c
  struct allocator_counter *counter = allocator_counter_of_program();
  int install_status = allocator_counter_install(counter);
  if (install_status != 0) {
    return EXIT_FAILURE;
  }
  return unit_test_run_counted_groups(groups, 2, allocator_counter_blocks_of_context, counter);
  ```

- **Without a block count,** call `unit_test_run_groups(groups, 2)`. The checks, the open files and
  the folder still decide.
- **A group may run groups itself.** All lines of such a run count as one failure for the group
  around it, which gives that failure back from the exit code:

  ```c
  int status = unit_test_run_groups(groups, 2);
  failure_count += (status == EXIT_SUCCESS) ? 0 : 1;
  ```

  A check of the exit code, such as `unit_test_int()`, would count the run a second time. It prints
  a failure of its own, and the line of the group says then that a failure wasn't given back.
- **A run of groups begins outside a case.** One that begins within a case fails with a line, and
  ends the case.

### Example: give a reader every damaged copy of a text

`read_table()` stands for the function that you test. It gets the text cut short at each place, with
each byte replaced by up to eight others, left out and doubled, and at last the text as it is. It
returns `true` when it did right: it took the text, or refused it as it should.

```c
#include <stdbool.h>
#include <stdlib.h>
#include <test_damaged_texts.h>

/** The function to test: it takes every text that it is given. */
static bool read_table(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return true;
}

int main(void) {
  size_t failures = unit_test_damaged_texts("a CSV table", "id;1\n", 5, read_table, NULL);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] a CSV table.
```

- **A failure names the damage and its place,** such as
  `[Failed] a CSV table: byte 17 replaced by a zero byte.` At most ten are printed, and then their
  number. The function returns how many there are.
- **Each copy is a block of exactly its length,** with no zero byte behind it. So AddressSanitizer
  and Valgrind see a reader that looks one byte too far.

### Example: find a call whose arrays share memory

`scale()` stands for the function that you test. It writes a result for each number of its input, so
it has to refuse an output that begins inside the input or the gains: it would write over numbers
that it still needs. Only the input's own place is allowed.

```c
#include <stdbool.h>
#include <stdlib.h>
#include <test_arrays.h>

#define COUNT 3

/** Tell whether two arrays share a number. Both are parts of one array here. */
static bool share_numbers(const double *first, const double *second) {
  return first < &second[COUNT] && second < &first[COUNT];
}

/** The function to test: multiply each number with its gain. 1 when it refuses the call. */
static int scale(const double *input, const double *gains, double *output) {
  if (share_numbers(gains, output) || (input != output && share_numbers(input, output))) {
    return 1;
  }
  for (int i = 0; i < COUNT; i++) {
    output[i] = input[i] * gains[i];
  }
  return 0;
}

/** Call it with its arrays where the check wants them. true when it takes the call. */
static bool run_scale(void *const *arrays, void *context) {
  (void)context;
  return scale(arrays[0], arrays[1], arrays[2]) == 0;
}

int main(void) {
  const struct unit_test_shared_array arrays[] = {
    {.name = "the input", .count = COUNT},
    {.name = "the gains", .count = COUNT},
    {.name = "the output", .count = COUNT, .is_written = true, .in_place_of = "the input"},
  };
  const struct unit_test_shared_call call = {
    .name = "scale()",
    .run = run_scale,
    .arrays = arrays,
    .array_count = 3,
  };
  size_t failures = unit_test_shared_memory(&call);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints a line for each two arrays:

```text
[Passed] scale(): the input and the gains.
[Passed] scale(): the input and the output.
[Passed] scale(): the gains and the output.
```

- **A failure says how the arrays stood.** A function that compares only where its arrays begin
  gives `[Failed] scale(): the gains and the output: with the output at index 1 of the gains, it is
  taken, and has to be refused.`
- **The results count too.** The function gets the same numbers each time, so a call that is taken
  has to write what it writes with all arrays apart. A function that works in place, and gives other
  numbers there, fails.
- **Name every array that the call uses,** also those that stand in an object, such as the weights
  of a layer. `run_scale()` is the place to put them there.
- **`float` and `long double`:** say it with `.number_type = UNIT_TEST_FLOAT` or
  `UNIT_TEST_LONG_DOUBLE`. All arrays of a call have one type. An array of another type, such as
  whole numbers for the labels, goes into the context, and this check doesn't try it.

### Example: check a gradient

A backward pass calculates how the loss changes with each weight. `unit_test_measure_slopes()`
measures the same: it moves each weight a little, up and down, and looks at the loss.

```c
#include <stdlib.h>
#include <test.h>
#include <test_numbers.h>

#define COUNT 3

/** The loss: the sum of the third powers of the weights. */
static double calculate_loss(void *context) {
  const double *weights = context;
  double loss = 0;
  for (int i = 0; i < COUNT; i++) {
    loss += weights[i] * weights[i] * weights[i];
  }
  return loss;
}

/** The function to test: how the loss changes with each weight. */
static void calculate_gradient(const double *weights, double *gradient) {
  for (int i = 0; i < COUNT; i++) {
    gradient[i] = 3 * weights[i] * weights[i];
  }
}

int main(void) {
  double weights[COUNT] = {0.5, -0.25, 1.5};
  double gradient[COUNT];
  calculate_gradient(weights, gradient);
  double slopes[COUNT] = {0};
  int status = unit_test_measure_slopes(weights, COUNT, 1e-4, calculate_loss, weights, slopes);
  size_t failures = unit_test_int("the slopes: can be measured", status, 0);
  struct unit_test_tolerance tolerance = unit_test_within(1e-9);
  failures += unit_test_close_array("calculate_gradient()", tolerance, gradient, slopes, COUNT);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] the slopes: can be measured.
[Passed] calculate_gradient().
```

- **The step 1e-4 fits weights around 1.** The error shrinks with the fourth power of the step,
  until the digits of a `double` run out: with 1e-6 it is about a hundred times as large.
- **Each weight has its own bits again** afterwards.
- **A loss that isn't a finite number gives a 1,** so a test doesn't compare with a slope that was
  never measured.
- **Give the loss the same draws in each call,** when it has a dropout.

### Example: run a function on several threads

A function that several threads may use has to be tested with threads that are inside at the same
time. `unit_test_run_threads()` lets none begin before the last one has started:

```c
#include <stdatomic.h>
#include <stdlib.h>
#include <test.h>
#include <test_threads.h>

#define THREAD_COUNT 4
#define ROUND_COUNT 10000

/** The counter to test. */
static atomic_int counter = 0;

/** What each thread runs. It gives the number of its failures. */
static size_t count_up(void *context) {
  (void)context;
  for (int i = 0; i < ROUND_COUNT; i++) {
    atomic_fetch_add(&counter, 1);
  }
  return 0;
}

int main(void) {
  void *const contexts[THREAD_COUNT] = {NULL};
  size_t failed_count = unit_test_run_threads(count_up, contexts, THREAD_COUNT);
  size_t failures = unit_test_size("count_up(): each thread went well", failed_count, 0);
  int count = atomic_load(&counter);
  failures += unit_test_int("count_up(): no step is lost", count, THREAD_COUNT * ROUND_COUNT);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] count_up(): each thread went well.
[Passed] count_up(): no step is lost.
```

### Example: wait for another thread

A test sometimes needs a thread to be at some place before it goes on. A loop that waits for it
hangs when the thread never comes there, and nobody sees which check it was.
`unit_test_has_reached()` ends after 60 seconds:

```c
#include <stdatomic.h>
#include <stdbool.h>
#include <stdlib.h>
#include <test.h>
#include <test_threads.h>

/** How many threads are inside. */
static atomic_size_t inside_count = 0;

/** Count itself, and wait until both are inside at the same time. It gives 0 when they were. */
static size_t meet_the_other(void *context) {
  (void)context;
  atomic_fetch_add(&inside_count, 1);
  bool are_both_inside = unit_test_has_reached(&inside_count, 2);
  return are_both_inside ? 0 : 1;
}

int main(void) {
  void *const contexts[2] = {NULL};
  size_t failed_count = unit_test_run_threads(meet_the_other, contexts, 2);
  size_t failures = unit_test_size("two threads: both are inside at once", failed_count, 0);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[Passed] two threads: both are inside at once.
```

- **The number only grows:** each thread that comes adds 1. For a flag that another thread sets,
  there is `unit_test_is_set()`.
- **One minute in all:** when a wait has ended without its number, no later one in the program
  lasts. So a mistake that keeps every thread away doesn't cost a minute in each test.

### Which comparison to use

| You want to know | Use |
|---|---|
| Is a count, a size, an exit code, or a yes or a no the right one? | `unit_test_size()`, `unit_test_int()` or `unit_test_bool()` |
| Is the number exactly this one? | `unit_test_value()` |
| Is it close enough to the one that I calculated by hand? | `unit_test_close_value()` with `unit_test_within(1e-12)` |
| How far may a result be from a large or a small number? | `unit_test_within_part()` with a part such as `4 * DBL_EPSILON` |
| Are all numbers of an array right? | `unit_test_array()` or `unit_test_close_array()` |
| Do two runs give the same result, to the last bit? | `unit_test_identical()` |
| Is the sign of a zero right? | `unit_test_is_same_number()`, and report the answer |
| Are several numbers or arrays right, in one check? | `unit_test_is_close()` or `unit_test_are_same_numbers()` for each, and report the answer |
| Is a text the right one? | `unit_test_text()` |
| Did a function write the right text to a file? | `unit_test_stream_text()`, or `unit_test_file_text()` with its path |
| Did two runs write the same file? | `unit_test_streams()` |
| Did a refused call write anything into my array? | `unit_test_mark_doubles()` before it, and `unit_test_count_changed_doubles()` after it. For any other type: `unit_test_mark_bytes()` and `unit_test_count_changed_bytes()` |
| Is a refused call's pointer `NULL`? | `unit_test_null()` |
| Anything else | your own comparison, with `unit_test_report()` |

The marks show that a call changes an array, and not that it adds to what stands there: as a
`double`, a mark is about -2.5e-127. For a function that has to write over old values, fill the
array with an ordinary number such as 99, and compare the results.

### Compiling

Save the example as `mean_test.c`, and link it with the library. Only your tests need it, never your
program:

```bash
gcc -o mean_test mean_test.c -ltest
```

With the static library, the test program doesn't need it when it runs:

```bash
gcc -o mean_test mean_test.c libtest.a
```

## API

Each function is described in its header:

| Header | What it has |
|---|---|
| [`test.h`](include/test.h) | the line of a check, the comparisons of a `double`, an array and a text, and the groups of a test program |
| [`test_float.h`](include/test_float.h), [`test_long_double.h`](include/test_long_double.h) | the comparisons for a `float` and a `long double` |
| [`test_files.h`](include/test_files.h) | streams and files with a text, disks that are full, and the open files |
| [`test_status_codes.h`](include/test_status_codes.h) | the three answers of a search for a file, and a sentence for each |
| [`test_surroundings.h`](include/test_surroundings.h) | another language, a limit for files, and the standard error |
| [`test_arrays.h`](include/test_arrays.h) | what a call wrote into an array, and arrays that share memory |
| [`test_damaged_texts.h`](include/test_damaged_texts.h) | every damaged copy of a text |
| [`test_numbers.h`](include/test_numbers.h) | numbers in the place of random ones, and the slopes for a gradient |
| [`test_threads.h`](include/test_threads.h) | several threads at the same time, and a wait for one of them |

| Function | What it does |
|---|---|
| `unit_test_report()` | prints whether a check passed that no other function can make |
| `unit_test_begin_case()`, `unit_test_begin_numbered_case()`, `unit_test_end_case()` | give the name of a case, such as the row of a table, to the line of each check between them |
| `unit_test_bool()`, `unit_test_int()`, `unit_test_size()` | compare a yes or a no, an `int`, or a `size_t` with the one that is expected |
| `unit_test_null()` | checks that a pointer is `NULL` |
| `unit_test_value()`, `unit_test_valuef()`, `unit_test_valuel()` | compare a `double`, a `float` or a `long double` with the one that is expected, and allow no difference |
| `unit_test_within()`, `unit_test_within_part()` | make a tolerance: a distance, or a part of the expected number |
| `unit_test_close_value()`, `unit_test_close_valuef()`, `unit_test_close_valuel()` | compare a number with the one that is expected, within a tolerance |
| `unit_test_array()`, `unit_test_close_array()` | compare each number of two arrays of `double`, without a tolerance and with one |
| `unit_test_identical()` | compares the bits of two arrays of `double` |
| `unit_test_text()` | compares two texts |
| `unit_test_is_same_number()`, `unit_test_is_same_numberf()`, `unit_test_is_same_numberl()` | tell whether two numbers have the same value and the same sign, and print nothing |
| `unit_test_are_same_numbers()` | tells the same of two arrays of `double` |
| `unit_test_is_close()`, `unit_test_is_closel()` | tell whether a `double` or a `long double` is close to the one that is expected, and print nothing |
| `unit_test_long_double_epsilon()` | gives the distance from 1 to the next `long double`, as the program really calculates |
| `unit_test_run_groups()` | runs the groups of a test program, each in a folder of its own when it asks for one, and finds the one that fails, loses a failure, leaves a file open, or leaves something in its folder |
| `unit_test_run_counted_groups()` | does the same, and finds the group that leaves a block of memory |
| `unit_test_open_text()`, `unit_test_open_bytes()` | open a file with a text, or with bytes among which a zero byte may stand |
| `unit_test_open_pipe()`, `unit_test_open_pipe_bytes()` | open a pipe that gives a text, or bytes among which a zero byte may stand |
| `unit_test_open_unfinished_pipe()` | opens a pipe whose read fails after its text |
| `unit_test_open_full_disk()`, `unit_test_open_nearly_full_disk()` | open a disk that is full, and one that takes some bytes and is full then |
| `unit_test_stream_text()`, `unit_test_stream_bytes()` | compare what a stream holds with a text, or with bytes |
| `unit_test_streams()` | compares what two streams hold |
| `unit_test_has_stream_bytes()`, `unit_test_has_file_bytes()` | tell whether a stream or a file holds some bytes and nothing else, and print nothing |
| `unit_test_write_text()`, `unit_test_write_bytes()` | write a file for the test |
| `unit_test_find_file()` | tells whether something has a path: found, not found, or the system can't look |
| `unit_test_find_status_text()` | gives the sentence for such an answer |
| `unit_test_count_open_files()`, `unit_test_count_inherited_files()` | count how many files the process has open, and how many of them a program would get that it starts |
| `unit_test_in_language()` | runs checks in a language in which numbers look different |
| `unit_test_with_file_limit()` | makes a call while no file may grow above a size, as on a full disk |
| `unit_test_error_text()` | compares what a call writes to the standard error with a text |
| `unit_test_mark_doubles()`, `unit_test_count_changed_doubles()` | mark an array, and count the numbers that a call has changed in it |
| `unit_test_mark_bytes()`, `unit_test_count_changed_bytes()` | do the same with the bytes of any other type |
| `unit_test_shared_memory()` | lets each two arrays of a call share memory, and reports those with which the function did wrong |
| `unit_test_damaged_texts()` | gives a function every damaged copy of a text, and reports each one that it did wrong with |
| `unit_test_next_number()` | gives the next one of some planned numbers, in the place of a random generator |
| `unit_test_measure_slopes()` | measures how a loss changes with each value, to check a gradient |
| `unit_test_run_threads()` | runs a function on several threads at the same time, and adds up their failures |
| `unit_test_has_reached()`, `unit_test_is_set()` | tell whether another thread makes a number large enough, or sets a flag, within 60 seconds |

## How it is built

A test calls one function for each check, and each check prints one line. The files of `src/` are
five groups around that line:

| Part | Files |
|---|---|
| **The line of a check** | `check.c` prints that a check passed, writes each line out at once, counts the lines of failures, keeps the name of the open case, and refuses a check without a name. `unit_test_report()` is the check whose result the test has found itself |
| **The comparisons** | `compare_results.c`, `compare_numbers.c`, `compare_arrays.c`, `compare_texts.c` and `compare_streams.c`: each one finds the first difference, and shows it. `errors.c` does so with what a call writes to the standard error. `tolerance.c` says how far a number may be from the expected one |
| **What a test needs** | `file.c` has files, `system_file.c` tells whether something has a path and limits the size of a file, `status_codes.c` has the sentence for each answer about a path, `system_stream.c` has pipes and full disks, `language.c` a language in which numbers look different, `planned_numbers.c` numbers in the place of random ones, and `marks.c` a mark that shows whether a call has written into an array. `path.c` joins the path of the folder |
| **The checks that call a function many times** | `damaged_texts.c` gives it every damaged copy of a text. `slopes.c` moves each value of a loss, `threads.c` runs a function on several threads at once, and `wait.c` lets one of them wait for another. `shared_memory.c` lets its arrays share memory: `shared_call.c` has the description of the call, and `shared_room.c` the room in which the arrays stand |
| **The groups of a test program** | `group.c` runs them, `folder.c` makes the folder of a group, and `open_files.c` counts the open files before and after each one. It also counts those that another program would get |

A comparison goes the same way in each file. `unit_test_text()`, for example:

1. It refuses what it can't compare, such as a check without a name, and says so in the line.
2. It looks for the first place where the two differ.
3. It prints one line: `[Passed]` with the name, or `[Failed]` with what stands there and what is
   expected.
4. It writes the line out, so a crash in the next check doesn't take it along, and gives the number
   of its failures: 0 or 1.

The functions with `internal` in their names are for these files only.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests. What a failing check prints is in `tests/expected/failures.txt`. The tests set two
   languages, `es_ES.utf8` and `ps_AF.utf8`. The script builds them with `localedef`, which needs
   the files of the package `locales`.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 3.4.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libtest by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libtest

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
