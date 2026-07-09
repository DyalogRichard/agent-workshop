#include "ctest.h"
#include "cyclonedx.h"
#include "deps.h"
#include "lexer.h"
#include "model.h"
#include "parser.h"

#include <stdlib.h>
#include <string.h>

static char *render_doc(const comp_list_t *l)
{
    char *buf = NULL;
    size_t sz = 0;
    FILE *f = open_memstream(&buf, &sz);
    sbom_options_t opt = {
        .timestamp = "2026-07-09T00:00:00Z",
        .serial_number = "urn:uuid:00000000-0000-4000-8000-000000000000",
        .tool_name = "sbom",
        .tool_version = "0.1.0",
    };
    cyclonedx_write(f, l, &opt);
    fclose(f);
    return buf;
}

static void test_empty_bom(void)
{
    comp_list_t l;
    comp_list_init(&l);
    char *s = render_doc(&l);
    CHECK(strstr(s, "\"$schema\": \"http://cyclonedx.org/schema/bom-1.7.schema.json\"") != NULL);
    CHECK(strstr(s, "\"bomFormat\": \"CycloneDX\"") != NULL);
    CHECK(strstr(s, "\"specVersion\": \"1.7\"") != NULL);
    CHECK(strstr(s, "\"version\": 1") != NULL);
    CHECK(strstr(s, "\"components\": []") != NULL);
    CHECK(strstr(s, "\"dependencies\": []") != NULL);
    CHECK(strstr(s, "\"component\":") == NULL); /* no primary component */
    free(s);
    comp_list_free(&l);
}

static void test_mapping_and_dependencies(void)
{
    logical_lines_t ll;
    char err[256];
    lex("% 0\n> app\ntype: A\nname: App\nlicence-id: MIT\n"
        "% 1\n> lib\ntype: L\nname: Lib\n"
        "licence-expression: BSD-3-Clause WITH PCRE2-exception\n"
        "website: https://example.com/\nused-by: app\n",
        &ll);
    comp_list_t l;
    CHECK_INT(parse(&ll, '\0', &l, err, sizeof err), 0);
    logical_lines_free(&ll);
    deps_process(&l);

    char *s = render_doc(&l);
    CHECK(strstr(s, "\"bom-ref\": \"app\"") != NULL);           /* root in metadata */
    CHECK(strstr(s, "\"bom-ref\": \"lib\"") != NULL);           /* lib in components */
    CHECK(strstr(s, "\"id\": \"MIT\"") != NULL);
    CHECK(strstr(s, "\"expression\": \"BSD-3-Clause WITH PCRE2-exception\"") != NULL);
    CHECK(strstr(s, "\"type\": \"website\"") != NULL);
    CHECK(strstr(s, "\"ref\": \"app\"") != NULL);
    CHECK(strstr(s, "\"dependsOn\"") != NULL);
    free(s);
    comp_list_free(&l);
}

int main(void)
{
    test_empty_bom();
    test_mapping_and_dependencies();
    return CTEST_DONE();
}
