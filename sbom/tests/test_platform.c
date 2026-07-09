#include "ctest.h"
#include "platform.h"

int main(void)
{
    /* No qualifier: always processed. */
    CHECK(platform_match(NULL, '\0') == 1);
    CHECK(platform_match(NULL, 'W') == 1);

    /* No -D: everything processed regardless of qualifier. */
    CHECK(platform_match("W", '\0') == 1);
    CHECK(platform_match("", '\0') == 1);

    /* -D given, non-empty qualifier: match on letter membership. */
    CHECK(platform_match("W", 'W') == 1);
    CHECK(platform_match("WO", 'O') == 1);
    CHECK(platform_match("WO", 'A') == 0);
    CHECK(platform_match("W", 'O') == 0);

    /* -D given, empty "[]": never processed. */
    CHECK(platform_match("", 'W') == 0);

    return CTEST_DONE();
}
