#include <stdio.h>

#include "registry.h"
#include "unittest.h"

static void test_ok(UnittestResult *result)
{
    unittest_result_ok(result);
}

static void test_fail(UnittestResult *result)
{
    unittest_result_fail(result, "failed");
}

static void test_error(UnittestResult *result)
{
    unittest_result_error(result, "error");
}

static int destroy(void)
{
    unittest_destroy(NULL);

    Unittest *test = unittest_create_test("test", test_ok);
    if (!test)
        return TEST_ERROR;

    unittest_destroy(test);
    return TEST_SUCCESS;
}
REGISTER_TEST("unittest_destroy", destroy);

static int create_test(void)
{
    Unittest *test = unittest_create_test("test", test_ok);
    if (!test)
        return TEST_FAILURE;
    unittest_destroy(test);
    return TEST_SUCCESS;
}
REGISTER_TEST("unittest_create_test", create_test);

static int tear_down(void)
{
    unittest_tear_down();
    unittest_setup();
    unittest_tear_down();
    return TEST_SUCCESS;
}
REGISTER_TEST("unittest_tear_down", tear_down);

static int setup(void)
{
    if (unittest_setup() == -1)
    {
        unittest_tear_down();
        return TEST_FAILURE;
    }
    unittest_tear_down();
    return TEST_SUCCESS;
}
REGISTER_TEST("unittest_setup", setup);

static int register_test(void)
{
    Unittest *test = unittest_create_test("test", test_ok);
    if (unittest_register(test) != -1)
    {
        unittest_destroy(test);
        return TEST_FAILURE;
    }

    if (unittest_setup() == -1)
    {
        unittest_destroy(test);
        return TEST_ERROR;
    }

    if (unittest_register(test) != 0)
    {
        unittest_destroy(test);
        unittest_tear_down();
        return TEST_FAILURE;
    }

    if (unittest_register(test) != -1)
    {
        unittest_destroy(test);
        test = NULL;
        unittest_tear_down();
        return TEST_FAILURE;
    }

    unittest_tear_down();
    return TEST_SUCCESS;
}
REGISTER_TEST("unittest_register", register_test);

static int add_dependency(void)
{
    if (unittest_setup() == -1)
        return TEST_ERROR;

    Unittest *ok = unittest_create_test("test_ok", test_ok);
    if (unittest_register(ok) == -1)
    {
        unittest_destroy(ok);
        unittest_tear_down();
        return TEST_ERROR;
    }

    Unittest *fail = unittest_create_test("test_fail", test_fail);
    if (unittest_register(fail) == -1)
    {
        unittest_destroy(fail);
        unittest_tear_down(); /* Frees `ok` and resets global state safely */
        return TEST_ERROR;
    }

    Unittest *err = unittest_create_test("test_error", test_error);
    if (unittest_register(err) == -1)
    {
        unittest_destroy(err);
        unittest_tear_down(); /* Frees `ok` and `fail` safely */
        return TEST_ERROR;
    }

    // ok -> fail -> err, ok -> err
    if (unittest_add_dependency(ok, fail) != 0 ||
        unittest_add_dependency(fail, err) != 0 ||
        unittest_add_dependency(ok, err) != 0)
    {
        unittest_tear_down();
        return TEST_FAILURE;
    }

    unittest_tear_down();
    return TEST_SUCCESS;
}
REGISTER_TEST("unittest_add_dependency", add_dependency);
static int run_all(void)
{
    const char *msg;
    unittest_setup();

    Unittest *t = unittest_create_test("test", test_ok);
    if (!t || unittest_register(t) != 0)
    {
        unittest_destroy(t);
        msg = "unable to create or register test";
        goto error;
    }

    if (unittest_run_all(NULL) != 0)
    {
        msg = "failed to run all";
        goto failure;
    }

    unittest_tear_down();
    unittest_setup();

    Unittest *suite = unittest_create_suite("suite");
    if (!suite || unittest_register(suite) != 0)
    {
        unittest_destroy(suite);
        msg = "unable to create or register suite";
        goto failure;
    }

    for (int i = 0; i < 10; i++)
    {
        if (unittest_add_test(suite, "test", test_ok) != 0)
        {
            msg = "unable to add test";
            goto failure;
        }
    }

    struct unittest_opts opts = {
        .level = UNITTEST_VERBOSE,
        .timeout_ms = 100};

    if (unittest_run_all(&opts) != 0)
    {
        msg = "failed to run all";
        goto failure;
    }

    unittest_print_all(opts.level);

    unittest_setup();

    Unittest *ok = unittest_create_test("test_ok", test_ok);
    Unittest *fail = unittest_create_test("test_fail", test_fail);
    Unittest *err = unittest_create_test("test_error", test_error);
    suite = unittest_create_suite("suite_ok");

    if (unittest_register(ok) != 0 ||
        unittest_register(fail) != 0 ||
        unittest_register(err) != 0 ||
        unittest_register(suite) != 0)
    {
        msg = "unable to register tests/suite";
        goto error;
    }

    for (int i = 0; i < 5; i++)
        unittest_add_test(suite, "test_suite_ok", test_ok);

    // err -> fail -> ok, fail -> suite
    unittest_add_dependency(fail, ok);
    unittest_add_dependency(fail, suite);
    unittest_add_dependency(err, fail);

    if (unittest_run_all(&opts) == 0)
    {
        msg = "failed to taint connected component";
        goto failure;
    }
    unittest_print_all(opts.level);

    unittest_tear_down();
    return TEST_SUCCESS;

failure:
    printf("%s\n", msg);
    unittest_tear_down();
    return TEST_FAILURE;

error:
    printf("%s\n", msg);
    unittest_tear_down();
    return TEST_ERROR;
}
REGISTER_TEST("unittest_run_all", run_all);
