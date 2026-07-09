#ifndef SBOM_MODEL_H
#define SBOM_MODEL_H

#include <stddef.h>

typedef enum { CT_APPLICATION, CT_LIBRARY, CT_DATA, CT_FILE } comp_type_t;

/* One component. String fields are NULL when undefined (an empty input value is
   equivalent to no definition). used_by is the raw inverted-dependency input;
   depends_on is computed from it. */
typedef struct {
    char *id;                 /* component-ID, used verbatim as CycloneDX bom-ref */
    comp_type_t type;
    int has_type;             /* type is required; set once parsed */
    char *publisher;
    char *name;
    char *sort_as;
    char *version;
    char *description;
    char *licence_text;
    char *licence_id;
    char *licence_expression;
    char *licence_url;
    char *licence_file;       /* parsed for completeness; unused in SBOM output */
    char *copyright;
    char *cpe;
    char *purl;
    char *notices;
    char *website;
    char **used_by;
    size_t used_by_count;
    long section;

    char **depends_on;        /* computed: components this one uses */
    size_t depends_on_count;
} component_t;

typedef struct {
    component_t **items;
    size_t count;
    size_t cap;
} comp_list_t;

void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);

component_t *component_new(void);
void component_free(component_t *c);

void comp_list_init(comp_list_t *l);
void comp_list_push(comp_list_t *l, component_t *c);
component_t *comp_list_find(const comp_list_t *l, const char *id);
void comp_list_free(comp_list_t *l);

void strlist_push(char ***arr, size_t *n, const char *s);
void strlist_free(char **arr, size_t n);

const char *comp_type_string(comp_type_t t);

#endif
