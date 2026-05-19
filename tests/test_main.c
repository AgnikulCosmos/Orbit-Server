/*
 * test_main.c
 * -----------
 * Entry point for the TDMS test suite.
 * Defines the mock pipe table, runs all test groups,
 * and prints a final pass/fail summary.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* ── mock environment must come first ── */
#include "helpers/mock_pipes.h"      /* defines pipe_config_t, packet_job_t */
#include "helpers/mock_packets.h"

/* ── instantiate the global pipe table (only here, once) ── */
DEFINE_MOCK_PIPES

int g_tests_run    = 0;
int g_tests_passed = 0;
int g_tests_failed = 0;

/* ── bring in the modules under test ── */
#include "../storage/tdms_core.h"
#include "../storage/tdms_writer.h"

/* ─────────────────────────────────────────
   MINIMAL TEST FRAMEWORK
───────────────────────────────────────── */
// static int g_tests_run    = 0;
// static int g_tests_passed = 0;
// static int g_tests_failed = 0;

#define TEST_ASSERT(cond)                                                    \
    do {                                                                     \
        g_tests_run++;                                                       \
        if (cond) {                                                          \
            g_tests_passed++;                                                \
            printf("  [PASS] %s\n", #cond);                                 \
        } else {                                                             \
            g_tests_failed++;                                                \
            printf("  [FAIL] %s  (line %d)\n", #cond, __LINE__);           \
        }                                                                    \
    } while (0)

#define TEST_ASSERT_MSG(cond, msg)                                           \
    do {                                                                     \
        g_tests_run++;                                                       \
        if (cond) {                                                          \
            g_tests_passed++;                                                \
            printf("  [PASS] %s\n", msg);                                   \
        } else {                                                             \
            g_tests_failed++;                                                \
            printf("  [FAIL] %s  (line %d)\n", msg, __LINE__);             \
        }                                                                    \
    } while (0)

#define RUN_GROUP(name, fn)                                                  \
    do {                                                                     \
        printf("\n=== %s ===\n", name);                                     \
        fn();                                                                \
    } while (0)

/* ─────────────────────────────────────────
   SETUP / TEARDOWN
───────────────────────────────────────── */
void test_setup(void)
{
    mkdir(TDMS_DIR, 0755);
    tdms_init_all();
}

void test_teardown(void)
{
    tdms_close_all();
    /* remove all generated test files */
    system("rm -f " TDMS_DIR "/*.tdms");
}

/* ─────────────────────────────────────────
   FORWARD DECLARATIONS
   (defined in test_tdms_core.c and test_tdms_writer.c)
───────────────────────────────────────── */
void run_core_tests(void);
void run_writer_tests(void);

/* ─────────────────────────────────────────
   MAIN
───────────────────────────────────────── */
int main(void)
{
    printf("====================================\n");
    printf("  TDMS Test Suite\n");
    printf("  Output dir: %s\n", TDMS_DIR);
    printf("====================================\n");

    RUN_GROUP("CORE TESTS",   run_core_tests);
    RUN_GROUP("WRITER TESTS", run_writer_tests);

    printf("\n====================================\n");
    printf("  Results: %d run | %d passed | %d failed\n",
           g_tests_run, g_tests_passed, g_tests_failed);
    printf("====================================\n");

    return (g_tests_failed > 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}