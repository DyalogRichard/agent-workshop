#include "ctest.h"
#include "json.h"

#include <stdlib.h>

/* Render a node (consuming it) to a heap string via a memory stream. */
static char *render(jnode *n)
{
    char *buf = NULL;
    size_t sz = 0;
    FILE *f = open_memstream(&buf, &sz);
    jwrite(f, n);
    fclose(f);
    jfree(n);
    return buf;
}

static void test_string_escaping(void)
{
    /* value bytes: a " b \ c <nl> d <tab> <0x01> e - <UTF-8 e-acute> */
    char *s = render(jstr("a\"b\\c\nd\t\001e-\xC3\xA9"));
    CHECK_STREQ(s, "\"a\\\"b\\\\c\\nd\\t\\u0001e-\xC3\xA9\"\n");
    free(s);
}

static void test_int(void)
{
    char *s = render(jint(42));
    CHECK_STREQ(s, "42\n");
    free(s);
}

static void test_empty_containers(void)
{
    char *o = render(jobj());
    CHECK_STREQ(o, "{}\n");
    free(o);
    char *a = render(jarr());
    CHECK_STREQ(a, "[]\n");
    free(a);
}

static void test_pretty_object(void)
{
    jnode *o = jobj();
    jobj_add(o, "k", jstr("v"));
    jobj_add(o, "n", jint(3));
    char *s = render(o);
    CHECK_STREQ(s, "{\n  \"k\": \"v\",\n  \"n\": 3\n}\n");
    free(s);
}

static void test_nested_array(void)
{
    jnode *arr = jarr();
    jarr_add(arr, jstr("x"));
    jarr_add(arr, jstr("y"));
    jnode *o = jobj();
    jobj_add(o, "a", arr);
    char *s = render(o);
    CHECK_STREQ(s, "{\n  \"a\": [\n    \"x\",\n    \"y\"\n  ]\n}\n");
    free(s);
}

int main(void)
{
    test_string_escaping();
    test_int();
    test_empty_containers();
    test_pretty_object();
    test_nested_array();
    return CTEST_DONE();
}
