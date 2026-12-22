/*
 * A very small unit-test harness: no library, one header.
 *
 *   static void test_something(void) { CHECK(1 + 1 == 2); CHECK_INT(f(), 3); }
 *   int main(void) { RUN(test_something); return vtest_done(); }
 *
 * A failed check is printed with its file and line and the test carries on,
 * so one run reports every failure.
 */
#ifndef VTEST_H
#define VTEST_H

#include <stdio.h>
#include <string.h>

static int vtest_checks, vtest_failures, vtest_tests;

#define VTEST_FAIL(...) \
    do { \
        vtest_failures++; \
        printf("  FAIL %s:%d: ", __FILE__, __LINE__); \
        printf(__VA_ARGS__); \
        printf("\n"); \
    } while (0)

#define CHECK(cond) \
    do { \
        vtest_checks++; \
        if (!(cond)) \
            VTEST_FAIL("%s", #cond); \
    } while (0)

#define CHECK_INT(got, want) \
    do { \
        long vtest_g = (long)(got), vtest_w = (long)(want); \
        vtest_checks++; \
        if (vtest_g != vtest_w) \
            VTEST_FAIL("%s is %ld, expected %ld", #got, vtest_g, vtest_w); \
    } while (0)

#define CHECK_STR(got, want) \
    do { \
        const char *vtest_g = (got), *vtest_w = (want); \
        vtest_checks++; \
        if (strcmp(vtest_g, vtest_w)) \
            VTEST_FAIL("%s is \"%s\", expected \"%s\"", #got, vtest_g, vtest_w); \
    } while (0)

#define CHECK_PTR(got, want) \
    do { \
        const void *vtest_g = (got), *vtest_w = (want); \
        vtest_checks++; \
        if (vtest_g != vtest_w) \
            VTEST_FAIL("%s is %p, expected %p (%s)", #got, vtest_g, vtest_w, #want); \
    } while (0)

#define RUN(test) \
    do { \
        int vtest_before = vtest_failures; \
        vtest_tests++; \
        test(); \
        printf("%s %s\n", vtest_failures == vtest_before ? "ok  " : "FAIL", #test); \
    } while (0)

static int vtest_done(void)
{
    printf("%d tests, %d checks, %d failed\n", vtest_tests, vtest_checks, vtest_failures);
    return vtest_failures ? 1 : 0;
}

#endif
