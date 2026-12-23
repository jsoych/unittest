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
