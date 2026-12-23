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
