#include "ctest.h"
#include "lexer.h"

static void test_continuation_left_trims(void)
{
    logical_lines_t ll;
    lex("description: a \\\n            b", &ll);
    CHECK_INT(ll.count, 1);
    CHECK_STREQ(ll.lines[0], "description: a b");
    logical_lines_free(&ll);
}

static void test_trailing_backslash_at_eof(void)
{
    logical_lines_t ll;
    lex("x: y \\", &ll);
    CHECK_INT(ll.count, 1);
    CHECK_STREQ(ll.lines[0], "x: y ");
    logical_lines_free(&ll);
}

static void test_crlf_is_tolerated(void)
{
    logical_lines_t ll;
    lex("a: 1\r\nb: 2\r\n", &ll);
    CHECK_INT(ll.count, 2);
    CHECK_STREQ(ll.lines[0], "a: 1");
    CHECK_STREQ(ll.lines[1], "b: 2");
    logical_lines_free(&ll);
}

static void test_blank_and_comment_lines_dropped(void)
{
    logical_lines_t ll;
    lex("# a comment\n\n   \n  # indented comment\nx: 1\n", &ll);
    CHECK_INT(ll.count, 1);
    CHECK_STREQ(ll.lines[0], "x: 1");
    logical_lines_free(&ll);
}

static void test_comment_detected_after_join(void)
{
    logical_lines_t ll;
    lex("# c \\\nmore\nx: 1", &ll);
    CHECK_INT(ll.count, 1);
    CHECK_STREQ(ll.lines[0], "x: 1");
    logical_lines_free(&ll);
}

static void test_midvalue_backslash_preserved(void)
{
    logical_lines_t ll;
    lex("path: a\\b", &ll);
    CHECK_INT(ll.count, 1);
    CHECK_STREQ(ll.lines[0], "path: a\\b");
    logical_lines_free(&ll);
}

static void test_utf8_validation(void)
{
    CHECK(utf8_valid("hello", 5) == 1);
    CHECK(utf8_valid("\xC3\xA9", 2) == 1);       /* e-acute */
    CHECK(utf8_valid("\xE2\x8E\x95", 3) == 1);   /* APL quad U+2395 */
    CHECK(utf8_valid("\xFF", 1) == 0);           /* invalid lead byte */
    CHECK(utf8_valid("\x80", 1) == 0);           /* lone continuation */
    CHECK(utf8_valid("\xC3", 1) == 0);           /* truncated sequence */
    CHECK(utf8_valid("\xC0\xAF", 2) == 0);       /* overlong '/' */
}

int main(void)
{
    test_continuation_left_trims();
    test_trailing_backslash_at_eof();
    test_crlf_is_tolerated();
    test_blank_and_comment_lines_dropped();
    test_comment_detected_after_join();
    test_midvalue_backslash_preserved();
    test_utf8_validation();
    return CTEST_DONE();
}
