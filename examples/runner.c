#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unittest/unittest.h>

/* -------------------------------------------------------------------------- */
/* Test Functions                                                             */
/* -------------------------------------------------------------------------- */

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

/* -------------------------------------------------------------------------- */
/* Runner Example                                                             */
/* -------------------------------------------------------------------------- */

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

    unittest_add_dependency(test_a, test_b);
    unittest_add_dependency(test_b, test_c);
    unittest_add_dependency(test_a, suite_1);
    unittest_add_dependency(suite_2, test_b);

    /* Run the schedule and print detailed results */
    unittest_run_all(NULL);
    unittest_print_all(UNITTEST_VERBOSE);

    /* You can also inspect a single node directly using its pointer: */
    printf("\n--- Single Node Inspection (%s) ---\n", unittest_get_name(suite_1));
    unittest_print_result(suite_1, unittest_get_result(suite_1), UNITTEST_DEFAULT);

    unittest_tear_down();
    return 0;
}
