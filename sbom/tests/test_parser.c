#include "ctest.h"
#include "lexer.h"
#include "model.h"
#include "parser.h"

static int run(const char *txt, char dcode, comp_list_t *out, char *err, size_t es)
{
    logical_lines_t ll;
    lex(txt, &ll);
    int rc = parse(&ll, dcode, out, err, es);
    logical_lines_free(&ll);
    return rc;
}

static void test_basic_component(void)
{
    comp_list_t l;
    char err[256];
    int rc = run("% 1\n> foo\ntype: L\nname: Foo\nversion: 1.0\n",
                 '\0', &l, err, sizeof err);
    CHECK_INT(rc, 0);
    CHECK_INT(l.count, 1);
    if (l.count == 1) {
        component_t *c = l.items[0];
        CHECK_STREQ(c->id, "foo");
        CHECK_INT(c->type, CT_LIBRARY);
        CHECK_STREQ(c->name, "Foo");
        CHECK_STREQ(c->version, "1.0");
        CHECK_INT(c->section, 1);
    }
    comp_list_free(&l);
}

static void test_required_and_validation_errors(void)
{
    comp_list_t l;
    char err[256];

    CHECK(run("> a\nname: A\n", '\0', &l, err, sizeof err) != 0);       /* no type */
    comp_list_free(&l);
    CHECK(run("> a\ntype: L\n", '\0', &l, err, sizeof err) != 0);       /* no name */
    comp_list_free(&l);
    CHECK(run("> a\ntype: X\nname: A\n", '\0', &l, err, sizeof err) != 0); /* bad type */
    comp_list_free(&l);
    CHECK(run("> a b\ntype: L\nname: A\n", '\0', &l, err, sizeof err) != 0); /* bad id */
    comp_list_free(&l);
    CHECK(run("> a\ntype: L\nname: A\n> a\ntype: L\nname: B\n",
              '\0', &l, err, sizeof err) != 0);                         /* dup id */
    comp_list_free(&l);
    CHECK(run("> a\ntype: L\nname: A\nbogus: x\n",
              '\0', &l, err, sizeof err) != 0);                         /* unknown kw */
    comp_list_free(&l);
    CHECK(run("name: A\n", '\0', &l, err, sizeof err) != 0);            /* kw before comp */
    comp_list_free(&l);
    CHECK(run("> a\ntype: L\nname: x\ntype: D\n",
              '\0', &l, err, sizeof err) != 0);                         /* dup keyword */
    comp_list_free(&l);
}

static void test_empty_value_is_undefined(void)
{
    comp_list_t l;
    char err[256];
    int rc = run("> a\ntype: L\nname: A\nversion:\ncpe:   \n",
                 '\0', &l, err, sizeof err);
    CHECK_INT(rc, 0);
    if (l.count == 1) {
        CHECK(l.items[0]->version == NULL);
        CHECK(l.items[0]->cpe == NULL);
    }
    comp_list_free(&l);
}

static void test_licence_constraints(void)
{
    comp_list_t l;
    char err[256];
    /* Two licence forms: error. */
    CHECK(run("> a\ntype: L\nname: A\nlicence-id: MIT\nlicence-text: Foo\n",
              '\0', &l, err, sizeof err) != 0);
    comp_list_free(&l);
    /* licence-url without licence-text: error. */
    CHECK(run("> a\ntype: L\nname: A\nlicence-id: MIT\nlicence-url: http://x\n",
              '\0', &l, err, sizeof err) != 0);
    comp_list_free(&l);
    /* licence-text + licence-url: ok. */
    CHECK(run("> a\ntype: L\nname: A\nlicence-text: Foo\nlicence-url: http://x\n",
              '\0', &l, err, sizeof err) == 0);
    comp_list_free(&l);
}

static void test_used_by_list(void)
{
    comp_list_t l;
    char err[256];
    int rc = run("> a\ntype: L\nname: A\nused-by: x, y ,z\n",
                 '\0', &l, err, sizeof err);
    CHECK_INT(rc, 0);
    if (l.count == 1) {
        component_t *c = l.items[0];
        CHECK_INT(c->used_by_count, 3);
        if (c->used_by_count == 3) {
            CHECK_STREQ(c->used_by[0], "x");
            CHECK_STREQ(c->used_by[1], "y");
            CHECK_STREQ(c->used_by[2], "z");
        }
    }
    comp_list_free(&l);
}

static void test_platform_filtering(void)
{
    comp_list_t l;
    char err[256];
    const char *txt =
        ">[W] win\ntype: L\nname: Win\n"
        ">[O] other\ntype: L\nname: Other\n"
        "> both\ntype: L\nname: Both\nversion[W]: 1\nversion[O]: 2\n";

    /* -D W: win kept, other skipped, both keeps version[W]. */
    CHECK_INT(run(txt, 'W', &l, err, sizeof err), 0);
    CHECK_INT(l.count, 2);
    CHECK(comp_list_find(&l, "win") != NULL);
    CHECK(comp_list_find(&l, "other") == NULL);
    component_t *both = comp_list_find(&l, "both");
    if (both)
        CHECK_STREQ(both->version, "1");
    comp_list_free(&l);

    /* -D O: other kept, win skipped, both keeps version[O]. */
    CHECK_INT(run(txt, 'O', &l, err, sizeof err), 0);
    CHECK(comp_list_find(&l, "other") != NULL);
    CHECK(comp_list_find(&l, "win") == NULL);
    both = comp_list_find(&l, "both");
    if (both)
        CHECK_STREQ(both->version, "2");
    comp_list_free(&l);

    /* No -D: divergent version[W]/version[O] both apply -> duplicate error (D1). */
    CHECK(run(txt, '\0', &l, err, sizeof err) != 0);
    comp_list_free(&l);
}

static void test_empty_qualifier(void)
{
    comp_list_t l;
    char err[256];
    const char *txt = ">[] gone\ntype: L\nname: Gone\n";
    /* No -D: included. */
    CHECK_INT(run(txt, '\0', &l, err, sizeof err), 0);
    CHECK_INT(l.count, 1);
    comp_list_free(&l);
    /* -D given: skipped. */
    CHECK_INT(run(txt, 'W', &l, err, sizeof err), 0);
    CHECK_INT(l.count, 0);
    comp_list_free(&l);
}

int main(void)
{
    test_basic_component();
    test_required_and_validation_errors();
    test_empty_value_is_undefined();
    test_licence_constraints();
    test_used_by_list();
    test_platform_filtering();
    test_empty_qualifier();
    return CTEST_DONE();
}
