#include "ctest.h"
#include "deps.h"
#include "lexer.h"
#include "model.h"
#include "parser.h"

static void build(const char *txt, comp_list_t *out)
{
    logical_lines_t ll;
    char err[256];
    lex(txt, &ll);
    int rc = parse(&ll, '\0', out, err, sizeof err);
    CHECK_INT(rc, 0);
    logical_lines_free(&ll);
    deps_process(out);
}

static component_t *at(comp_list_t *l, size_t i)
{
    return i < l->count ? l->items[i] : NULL;
}

static void test_sort_and_root(void)
{
    /* Sections order first; within a section, sort-key (sort-as else name). */
    comp_list_t l;
    build("% 0\n> root\ntype: A\nname: Root\n"
          "% 1\n> b\ntype: L\nname: Zebra\n"
          "> a\ntype: L\nname: Apple\n"
          "> c\ntype: L\nname: Mango\nsort-as: Aardvark\n",
          &l);
    CHECK_INT(l.count, 4);
    /* root (section 0) first; then section 1 by sort key: c(Aardvark), a(Apple), b(Zebra). */
    CHECK_STREQ(at(&l, 0)->id, "root");
    CHECK_STREQ(at(&l, 1)->id, "c");
    CHECK_STREQ(at(&l, 2)->id, "a");
    CHECK_STREQ(at(&l, 3)->id, "b");
    comp_list_free(&l);
}

static void test_used_by_inversion(void)
{
    /* lib is used-by app -> app depends on lib. */
    comp_list_t l;
    build("% 0\n> app\ntype: A\nname: App\n"
          "% 1\n> lib\ntype: L\nname: Lib\nused-by: app\n",
          &l);
    component_t *app = comp_list_find(&l, "app");
    component_t *lib = comp_list_find(&l, "lib");
    CHECK(app && lib);
    if (app) {
        CHECK_INT(app->depends_on_count, 1);
        if (app->depends_on_count == 1)
            CHECK_STREQ(app->depends_on[0], "lib");
    }
    if (lib)
        CHECK_INT(lib->depends_on_count, 0);
    comp_list_free(&l);
}

static void test_depends_on_is_sorted(void)
{
    /* app is used by nothing; three libs used-by app; depends_on follows
       sorted-user order: liba, libb, libc. */
    comp_list_t l;
    build("% 0\n> app\ntype: A\nname: App\n"
          "% 1\n> libc\ntype: L\nname: C\nused-by: app\n"
          "> liba\ntype: L\nname: A\nused-by: app\n"
          "> libb\ntype: L\nname: B\nused-by: app\n",
          &l);
    component_t *app = comp_list_find(&l, "app");
    CHECK(app != NULL);
    if (app) {
        CHECK_INT(app->depends_on_count, 3);
        if (app->depends_on_count == 3) {
            CHECK_STREQ(app->depends_on[0], "liba");
            CHECK_STREQ(app->depends_on[1], "libb");
            CHECK_STREQ(app->depends_on[2], "libc");
        }
    }
    comp_list_free(&l);
}

static void test_dangling_used_by_dropped(void)
{
    /* used-by references an undefined component -> edge dropped, no crash. */
    comp_list_t l;
    build("% 1\n> lib\ntype: L\nname: Lib\nused-by: ghost\n", &l);
    CHECK_INT(l.count, 1);
    CHECK_INT(l.items[0]->depends_on_count, 0);
    comp_list_free(&l);
}

int main(void)
{
    test_sort_and_root();
    test_used_by_inversion();
    test_depends_on_is_sorted();
    test_dangling_used_by_dropped();
    return CTEST_DONE();
}
