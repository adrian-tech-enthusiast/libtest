# libtest

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libtest/actions/workflows/unit-tests.yml) |

A C library of helpers for tests: compare numbers and arrays, and report each check. A comparison that
can't show anything fails, so no check passes by accident.

## Features

- **One line for each check,** such as `[Passed] mean(): three prices.` A failure also says what the number
  is and what it has to be, with enough digits to tell any two numbers apart.
- **Numbers with a tolerance:** a difference as large as the tolerance passes, so a tolerance of 0 asks for
  exactly this number.
- **Arrays:** a failure names the first number that differs.
- **The same bits:** for code that has to give the same result in every run.
- **Nothing passes by accident:** "not a number" passes only where you expect it. A tolerance that is
  negative or infinite, a missing array and an array without numbers all fail.
- **No dependencies:** plain C11 and its standard library. It allocates nothing, and needs no framework.

## Requirements

You need a C compiler, such as `gcc` or `clang`.

## Installation

There is no release yet. To build the library yourself, clone the repository, run
`.github/build.sh`, and then `.github/build.sh install`, which writes to `/usr/local`, or to the
folder in `PREFIX`:

```bash
git clone https://github.com/adrian-tech-enthusiast/libtest.git
cd libtest
.github/build.sh
sudo .github/build.sh install
sudo ldconfig
```

To put the library into your test program instead, link `libtest.a`.

## Usage

### Example: test a function

Each function returns 0 when the check passed and 1 when it failed. Add them up, and let the program say
whether anything failed:

```c
#include <math.h>
#include <stdlib.h>
#include <test.h>

// The function to test.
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
  int failures = unit_test_value("mean(): three prices", result, 3, 0);

  const double tenths[] = {0.1, 0.2, 0.3};
  result = mean(tenths, 3);
  failures += unit_test_value("mean(): numbers that a double can't hold exactly", result, 0.2, 1e-15);

  // Without numbers there is no mean, and "not a number" is what it has to say.
  result = mean(prices, 0);
  failures += unit_test_value("mean(): no numbers", result, NAN, 0);

  if (failures > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

It prints:

```
[Passed] mean(): three prices.
[Passed] mean(): numbers that a double can't hold exactly.
[Passed] mean(): no numbers.
```

When `mean()` forgets the last number, the first line is this one:

```
[Failed] mean(): three prices: it is 1.25, and 3 is expected, within 0.
```

### Which comparison to use

| You want to know | Use |
|---|---|
| Is the number close enough to the one that I calculated by hand? | `unit_test_value()` with a tolerance |
| Is it exactly this number? | `unit_test_value()` with the tolerance 0 |
| Are all numbers of an array right? | `unit_test_array()` |
| Do two runs give the same result, to the last bit? | `unit_test_identical()` |
| Is the sign of a zero right? | `unit_test_is_same_number()`, and report the answer |
| Anything else, such as a text or a pointer | your own comparison, with `unit_test_report()` |

### Compiling

Save the example as `mean_test.c`, and link it with the library. Only your tests need it, never your
program:

```bash
gcc -o mean_test mean_test.c -ltest
```

## API

Each function is described in [`include/test.h`](include/test.h):

| Function | What it does |
|---|---|
| `unit_test_report()` | prints whether a check passed |
| `unit_test_value()`, `unit_test_valuef()`, `unit_test_valuel()` | compare a `double`, a `float` or a `long double` with the one that is expected |
| `unit_test_array()` | compares two arrays of `double` with a tolerance |
| `unit_test_identical()`, `unit_test_identicalf()` | compare the bits of two arrays of `double` or `float` |
| `unit_test_is_same_number()`, `unit_test_is_same_numberf()`, `unit_test_is_same_numberl()` | tell whether two numbers have the same value and the same sign, and print nothing |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests. What a failing check prints is in `tests/expected/failures.txt`.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
