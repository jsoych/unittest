[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

# Unittest C Framework

A lightweight C testing framework modeled after Python’s `unittest` module. Designed to keep tests **easy to write**, **easy to read**, and **fast to run**, with process isolation, per-test timeouts, and DAG-based dependency scheduling.

## Quick Start

* [Install](#install)
* [Uninstall](#uninstall)
* [Documentation](#documentation)
* [Examples](#examples)

## Install

1. **Clone the repo**: `git clone https://github.com/jsoych/unittest.git`
2. **Change directory to unittest**: `cd unittest`
3. **Build the library and test suite**: `make`
4. **Install (optional)**: `sudo make install`

## Uninstall

1. **Change directory to unittest**: `cd unittest`
2. **Uninstall**: `sudo make uninstall`

## Documentation

View the prebuilt [API Reference Manual (PDF)](docs/unittest_manual.pdf), or regenerate it locally (requires `doxygen` and `pdflatex`):

```console
\$ make docs
```

## Examples

Build all examples into `build/examples/` with:

```console
\$ make examples
```

### Test

```c
#include <stdlib.h>
#include <unittest/unittest.h>

static void test_case(UnittestResult *result)
{
    int size = 3;
    int *arr = malloc(size * sizeof(int));
    if (!arr)
    {
        /* Report setup/allocation failures as test errors, not assertion failures. */
        unittest_result_error(result, "failed to create array");
        return;
    }

    for (int i = 0; i < size; i++)
        arr[i] = i;

    int sum = 0;
    for (int i = 0; i < size; i++)
        sum += arr[i];

    if (sum != 3)
    {
        unittest_result_fail(result, "unexpected sum (%d)", sum);
        free(arr);
        return;
    }

    unittest_result_ok(result);
    free(arr);
}

int main(void)
{
    Unittest *test = unittest_create_test("example", test_case);
    if (!test)
        return 1;

    /* Run with a 1s timeout and suppress progress output during execution. */
    struct unittest_opts opts = {.timeout_ms = 1000, .level = UNITTEST_QUIET};
    UnittestResult *result = unittest_run(test, &opts);
    if (!result)
    {
        unittest_destroy(test);
        return 1;
    }

    unittest_print_result(test, result, UNITTEST_VERBOSE);

    /* Caller owns both result and test in standalone mode. */
    unittest_result_destroy(result);
    unittest_destroy(test);
    return 0;
}
```

```console
\$ ./build/examples/test
.

======================================================================
OK: example

Ran test in 0.000s
```

### Suite

```c
#include <stdlib.h>
#include <unittest/unittest.h>

static void test_case_1(UnittestResult *result)
{
    int sum = 1 + 3;
    if (sum != 3)
    {
        unittest_result_fail(result, "unexpected value (%d)", sum);
        return;
    }
    unittest_result_ok(result);
}

static void test_case_2(UnittestResult *result)
{
    (void)result;
    void *ptr = (void *)0xdeadbeef;
    free(ptr); /* Intentional crash to show process isolation. */
}

int main(void)
{
    Unittest *suite = unittest_create_suite("example");
    if (!suite)
        return 1;

    unittest_add_test(suite, "test_1", test_case_1);
    unittest_add_test(suite, "test_2", test_case_2);

    /* Run suite with default options (no timeout, standard verbosity). */
    UnittestResult *result = unittest_run(suite, NULL);
    if (!result)
    {
        unittest_destroy(suite);
        return 1;
    }

    unittest_print_result(suite, result, UNITTEST_DEFAULT);

    /* Caller owns both result and suite in standalone mode. */
    unittest_result_destroy(result);
    unittest_destroy(suite);
    return 0;
}
```

```console
\$ ./build/examples/suite
FE

======================================================================
                               example

======================================================================
FAIL: test_1
----------------------------------------------------------------------
msg: unexpected value (4)

======================================================================
ERROR: test_2
----------------------------------------------------------------------
msg: terminated by signal

======================================================================
Ran 2 tests in 0.000s

ERROR (failures=1, errors=1)
```

### Runner

```c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unittest/unittest.h>

static void test_ok(UnittestResult *result)
{
    int value = 42;
    if (value != 42)
    {
        unittest_result_fail(result, "expected 42, got %d", value);
        return;
    }
    unittest_result_ok(result);
}

static void test_fail(UnittestResult *result)
{
    /* Simulate a failed system call / file open check */
    FILE *fp = fopen("/nonexistent/path/config.ini", "r");
    if (!fp)
    {
        unittest_result_fail(result, "fopen failed: %s", strerror(errno));
        return;
    }
    fclose(fp);
    unittest_result_ok(result);
}

static void test_error(UnittestResult *result)
{
    /* Simulate an unexpected setup/allocation error inside the test itself */
    int *buf = NULL;
    if (!buf)
    {
        unittest_result_error(result, "failed to allocate test fixture buffer");
        return;
    }
    unittest_result_ok(result);
}

int main(void)
{
    if (unittest_setup() != 0)
        return 1;

    /* Create 3 standalone tests (A = ok, B = fail, C = error) */
    Unittest *test_a = unittest_create_test("test_a_ok", test_ok);
    Unittest *test_b = unittest_create_test("test_b_fail", test_fail);
    Unittest *test_c = unittest_create_test("test_c_error", test_error);

    /* Create 2 suites: S1 = [ok, ok, ok], S2 = [ok, error] */
    Unittest *suite_1 = unittest_create_suite("suite_1_all_pass");
    unittest_add_test(suite_1, "check_1", test_ok);
    unittest_add_test(suite_1, "check_2", test_ok);
    unittest_add_test(suite_1, "check_3", test_ok);

    Unittest *suite_2 = unittest_create_suite("suite_2_mixed");
    unittest_add_test(suite_2, "check_1", test_ok);
    unittest_add_test(suite_2, "check_2", test_error);

    /* Register all tests and suites with the global schedule */
    unittest_register(test_a);
    unittest_register(test_b);
    unittest_register(test_c);
    unittest_register(suite_1);
    unittest_register(suite_2);

    /*
     * Build dependency DAG (from -> to means `from` depends on `to`):
     *        A ---> B ---> C
     *        |      ^
     *        v      |
     *        S1     S2
     */
    unittest_add_dependency(test_a, test_b);
    unittest_add_dependency(test_b, test_c);
    unittest_add_dependency(test_a, suite_1);
    unittest_add_dependency(suite_2, test_b);

    /* Run the schedule and print detailed results */
    unittest_run_all(NULL);
    unittest_print_all(UNITTEST_VERBOSE);

    /* Inspect a single node directly using its pointer */
    printf("\n--- Single Node Inspection (%s) ---\n", unittest_get_name(suite_1));
    unittest_print_result(suite_1, unittest_get_result(suite_1), UNITTEST_DEFAULT);

    unittest_tear_down();
    return 0;
}
```

```console
\$ ./build/examples/runner
E...

======================================================================
ERROR: test_c_error
----------------------------------------------------------------------
msg: failed to allocate test fixture buffer

Ran test in 0.000s

======================================================================
                           suite_1_all_pass

======================================================================
OK: check_1

Ran test in 0.000s

======================================================================
OK: check_2

Ran test in 0.000s

======================================================================
OK: check_3

Ran test in 0.000s

======================================================================
Ran 3 tests in 0.000s

OK (ok=3)
--- Single Node Inspection (suite_1_all_pass) ---


======================================================================
                           suite_1_all_pass

======================================================================
OK: check_1

======================================================================
OK: check_2

======================================================================
OK: check_3

======================================================================
Ran 3 tests in 0.000s

OK (ok=3)
```
