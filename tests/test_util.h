#ifndef GB_TEST_UTIL_H
#define GB_TEST_UTIL_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_test_checks;
static int g_test_failures;

#define CHECK(cond)                                                        \
    do {                                                                   \
        g_test_checks++;                                                   \
        if (!(cond)) {                                                     \
            g_test_failures++;                                             \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                  \
    } while (0)

#define CHECK_INT_EQ(actual, expected)                                     \
    do {                                                                   \
        long long _a = (long long)(actual);                                \
        long long _e = (long long)(expected);                              \
        g_test_checks++;                                                   \
        if (_a != _e) {                                                    \
            g_test_failures++;                                             \
            fprintf(stderr, "  FAIL %s:%d: %s (%lld) != %s (%lld)\n",      \
                    __FILE__, __LINE__, #actual, _a, #expected, _e);       \
        }                                                                  \
    } while (0)

#define CHECK_STR_EQ(actual, expected)                                     \
    do {                                                                   \
        const char *_a = (actual);                                         \
        const char *_e = (expected);                                       \
        g_test_checks++;                                                   \
        if (!_a || !_e || strcmp(_a, _e) != 0) {                           \
            g_test_failures++;                                             \
            fprintf(stderr, "  FAIL %s:%d: %s (\"%s\") != %s (\"%s\")\n",  \
                    __FILE__, __LINE__, #actual, _a ? _a : "(null)",       \
                    #expected, _e ? _e : "(null)");                        \
        }                                                                  \
    } while (0)

#define CHECK_BYTES_EQ(actual, expected, len)                              \
    do {                                                                   \
        g_test_checks++;                                                   \
        if (memcmp((actual), (expected), (len)) != 0) {                    \
            g_test_failures++;                                             \
            fprintf(stderr, "  FAIL %s:%d: %s != %s (%zu bytes)\n",        \
                    __FILE__, __LINE__, #actual, #expected, (size_t)(len)); \
        }                                                                  \
    } while (0)

#define TEST_RUN(fn)                                                       \
    do {                                                                   \
        int _before = g_test_failures;                                     \
        fn();                                                              \
        fprintf(stderr, "%s %s\n",                                         \
                g_test_failures == _before ? "ok  " : "FAIL", #fn);        \
    } while (0)

static int test_summary(const char *suite)
{
    if (g_test_failures != 0) {
        fprintf(stderr, "%s: %d of %d checks failed\n", suite,
                g_test_failures, g_test_checks);
        return 1;
    }
    fprintf(stderr, "%s: all %d checks passed\n", suite, g_test_checks);
    return 0;
}

#endif /* GB_TEST_UTIL_H */
