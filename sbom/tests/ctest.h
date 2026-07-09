#ifndef CTEST_H
#define CTEST_H

#include <stdio.h>
#include <string.h>

static int ctest_count = 0;
static int ctest_fail = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        ctest_count++;                                                         \
        if (!(cond)) {                                                         \
            ctest_fail++;                                                      \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                      \
    } while (0)

#define CHECK_STREQ(a, b)                                                      \
    do {                                                                       \
        ctest_count++;                                                         \
        const char *ca_ = (a), *cb_ = (b);                                     \
        if (!ca_ || !cb_ || strcmp(ca_, cb_) != 0) {                           \
            ctest_fail++;                                                      \
            fprintf(stderr, "  FAIL %s:%d: \"%s\" != \"%s\"\n", __FILE__,      \
                    __LINE__, ca_ ? ca_ : "(null)", cb_ ? cb_ : "(null)");     \
        }                                                                      \
    } while (0)

#define CHECK_INT(a, b)                                                        \
    do {                                                                       \
        ctest_count++;                                                         \
        long la_ = (long)(a), lb_ = (long)(b);                                 \
        if (la_ != lb_) {                                                      \
            ctest_fail++;                                                      \
            fprintf(stderr, "  FAIL %s:%d: %ld != %ld\n", __FILE__, __LINE__,  \
                    la_, lb_);                                                 \
        }                                                                      \
    } while (0)

#define CTEST_DONE()                                                           \
    (fprintf(stderr, "  %d checks, %d failures\n", ctest_count, ctest_fail),   \
     ctest_fail ? 1 : 0)

#endif
