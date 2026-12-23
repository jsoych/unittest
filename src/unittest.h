/**
 * @file    unittest.h
 * @brief   Public API for the C unit testing framework.
 * @author  John Soychak
 * @date    2026-12-21
 */
#ifndef UNITTEST_H
#define UNITTEST_H

/**
 * @name Constants, Enums & Types
 * @{
 */

/** @brief Double horizontal rule for major report dividers. */
#define DLINE \
	"\n\n======================================================================"

/** @brief Single horizontal rule for minor report dividers. */
#define HLINE \
	"\n----------------------------------------------------------------------"

/** @brief Output verbosity levels for test runs and result printing. */
enum unittest_verbosity_level
{
	UNITTEST_DEFAULT = 0, /**< Standard summary output. */
	UNITTEST_QUIET,		  /**< Suppresses non-essential output. */
	UNITTEST_VERBOSE,	  /**< Detailed per-test output. */
	UNITTEST_DEBUG		  /**< Full internal framework diagnostics. */
};

/**
 * @brief Status codes for test cases, suites, and framework or system failures.
 */
enum unittest_status_code
{
	UNITTEST_OK = 0, /**< All checks passed. */
	UNITTEST_FAIL,	 /**< One or more checks failed. */
	UNITTEST_ERROR,	 /**< Error occurred in the test itself. */
	UNITTEST_SYSERR	 /**< Internal framework or OS failure occurred. */
};

/** @brief Configuration options controlling test execution. */
struct unittest_opts
{
	int timeout_ms; /**< Per-test timeout in milliseconds (`-1` for no timeout). */
	int level;		/**< Output verbosity level (`UNITTEST_*`). */
};

/**
 * @brief Returns default execution options (`timeout_ms = -1`, `level = UNITTEST_DEFAULT`).
 * @return Initialized `struct unittest_opts` value.
 */
static inline struct unittest_opts unittest_opts_default(void)
{
	return (struct unittest_opts){
		.timeout_ms = -1,
		.level = UNITTEST_DEFAULT,
	};
}

/**
 * @brief Opaque unit test or test suite object.
 *
 * Standalone lifecycle: create -> run -> print -> destroy.
 * Managed lifecycle: setup -> create -> register -> run_all -> print_all -> tear_down.
 */
typedef struct Unittest Unittest;

/**
 * @brief Opaque container holding test outcomes and framework error diagnostics.
 *
 * Instances returned by `unittest_run()` are caller-owned and must be freed
 * with `unittest_result_destroy()`. Instances retrieved via
 * `unittest_get_result()` are framework-owned.
 */
typedef struct UnittestResult UnittestResult;

/** @brief Signature for a unit test case function. */
typedef void (*unittest_fn)(UnittestResult *);

/** @} */

/**
 * @name Framework Lifecycle
 * @{
 */

/**
 * @brief Initializes the global testing framework with default settings.
 * @return `0` on success, `-1` on failure.
 */
int unittest_setup(void);

/** @brief Tears down the global testing framework and frees all registered items. */
void unittest_tear_down(void);

/** @} */

/**
 * @name Test & Suite Construction
 * @{
 */

/**
 * @brief Creates a standalone unit test.
 *
 * Caller owns the returned pointer unless ownership is transferred via
 * `unittest_register()`.
 *
 * @param name Test name. Must not be `NULL`.
 * @param fn   Test function. Must not be `NULL`.
 * @return New `Unittest` instance, or `NULL` on failure.
 */
Unittest *unittest_create_test(const char *name, unittest_fn fn);

/**
 * @brief Creates a standalone empty test suite.
 *
 * Caller owns the returned pointer unless ownership is transferred via
 * `unittest_register()`.
 *
 * @param name Suite name. Must not be `NULL`.
 * @return New `Unittest` suite, or `NULL` on failure.
 */
Unittest *unittest_create_suite(const char *name);

/**
 * @brief Creates a test case and adds it to @p suite.
 * @return `0` on success, `-1` on failure.
 */
int unittest_add_test(Unittest *suite, const char *name, unittest_fn fn);

/**
 * @brief Destroys an unregistered @p ut and releases all owned resources.
 *
 * Safe to pass `NULL`. Do not call on a `Unittest` registered with the global
 * schedule (use `unittest_tear_down()` instead).
 */
void unittest_destroy(Unittest *ut);

/** @brief Returns the name of @p ut (owned by @p ut). */
const char *unittest_get_name(const Unittest *ut);

/** @} */

/**
 * @name Scheduling & Dependencies
 * @{
 */

/**
 * @brief Registers @p ut with the global test schedule.
 *
 * Transfers ownership of @p ut to the framework; it is freed automatically
 * during `unittest_tear_down()`. Do not call `unittest_destroy()` on a
 * registered `Unittest`.
 *
 * @param ut Test or suite to register. Must not be `NULL`.
 * @return `0` on success, `-1` if uninitialized, already registered, or on
 *         failure (caller retains ownership on failure).
 * @pre `unittest_setup()` must have been called.
 */
int unittest_register(Unittest *ut);

/**
 * @brief Adds a directed dependency so @p from depends on @p to (@p to runs before @p from).
 *
 * If @p to fails or errors, @p from is tainted and skipped during `unittest_run_all()`.
 *
 * @param from Dependent test or suite that runs after @p to.
 * @param to   Prerequisite test or suite that must run and pass before @p from.
 * @return `0` on success, `-1` if uninitialized, unregistered, or if a cycle is detected.
 * @pre Both @p from and @p to must be registered via `unittest_register()`.
 */
int unittest_add_dependency(Unittest *from, Unittest *to);

/** @} */

/**
 * @name Execution
 * @{
 */

/**
 * @brief Executes @p ut with the given options.
 *
 * Caller owns the returned `UnittestResult *` and must free it with
 * `unittest_result_destroy()`.
 *
 * @param ut   Test or suite to run. Must not be `NULL`.
 * @param opts Execution options, or `NULL` for defaults.
 * @return Newly allocated `UnittestResult`, or `NULL` on failure.
 * @pre @p ut must not be `NULL`.
 */
UnittestResult *unittest_run(Unittest *ut, const struct unittest_opts *opts);

/**
 * @brief Runs all registered tests.
 * @param opts Execution options, or `NULL` for defaults.
 * @return Highest-priority `UNITTEST_*` status code, or `-1` if uninitialized
 *         or on framework failure.
 * @pre `unittest_setup()` must have been called.
 */
int unittest_run_all(const struct unittest_opts *opts);

/** @} */

/**
 * @name Recording Test Outcomes
 * @{
 */

/**
 * @brief Marks @p result as passed (`UNITTEST_OK`).
 * @pre @p result must be a single test result (not a suite result).
 */
void unittest_result_ok(UnittestResult *result);

/**
 * @brief Marks @p result as failed (`UNITTEST_FAIL`) with an optional message.
 * @param result Active test result.
 * @param fmt    `printf`-style format string, or `NULL` for no message.
 * @param ...    Format arguments.
 * @pre @p result must be a single test result (not a suite result).
 */
void unittest_result_fail(UnittestResult *result, const char *fmt, ...);

/**
 * @brief Marks @p result as errored (`UNITTEST_ERROR`) with an optional message.
 * @param result Active test result.
 * @param fmt    `printf`-style format string, or `NULL` for no message.
 * @param ...    Format arguments.
 * @pre @p result must be a single test result (not a suite result).
 */
void unittest_result_error(UnittestResult *result, const char *fmt, ...);

/** @} */

/**
 * @name Results & Reporting
 * @{
 */

/**
 * @brief Retrieves the stored result for a registered @p ut after `unittest_run_all()`.
 * @param ut Registered test or suite.
 * @return Framework-owned `UnittestResult` (valid until `unittest_tear_down()`),
 *         or `NULL` if unregistered or not yet run.
 */
const UnittestResult *unittest_get_result(const Unittest *ut);

/**
 * @brief Prints @p ut and its @p result at the given verbosity @p level.
 * @pre @p ut and @p result must not be `NULL` and must have matching types
 *      (both tests or both suites).
 */
void unittest_print_result(const Unittest *ut,
						   const UnittestResult *result, int level);

/**
 * @brief Prints aggregated results for all registered tests.
 * @param level Verbosity level (`UNITTEST_*`).
 */
void unittest_print_all(int level);

/** @brief Destroys @p result and frees its resources. Safe to pass `NULL`. */
void unittest_result_destroy(UnittestResult *result);

/** @} */

#endif /* UNITTEST_H */
