#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) {
        fputs("sbom: out of memory\n", stderr);
        exit(2);
    }
    return p;
}

void *xrealloc(void *p, size_t n)
{
    void *q = realloc(p, n ? n : 1);
    if (!q) {
        fputs("sbom: out of memory\n", stderr);
        exit(2);
    }
    return q;
}

char *xstrdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);
    memcpy(p, s, n);
    return p;
}

component_t *component_new(void)
{
    component_t *c = xmalloc(sizeof *c);
    memset(c, 0, sizeof *c);
    return c;
}

void component_free(component_t *c)
{
    if (!c)
        return;
    free(c->id);
    free(c->publisher);
    free(c->name);
    free(c->sort_as);
    free(c->version);
    free(c->description);
    free(c->licence_text);
    free(c->licence_id);
    free(c->licence_expression);
    free(c->licence_url);
    free(c->licence_file);
    free(c->copyright);
    free(c->cpe);
    free(c->purl);
    free(c->notices);
    free(c->website);
    strlist_free(c->used_by, c->used_by_count);
    strlist_free(c->depends_on, c->depends_on_count);
    free(c);
}

void comp_list_init(comp_list_t *l)
{
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

void comp_list_push(comp_list_t *l, component_t *c)
{
    if (l->count == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 16;
        l->items = xrealloc(l->items, l->cap * sizeof *l->items);
    }
    l->items[l->count++] = c;
}

component_t *comp_list_find(const comp_list_t *l, const char *id)
{
    for (size_t i = 0; i < l->count; i++)
        if (strcmp(l->items[i]->id, id) == 0)
            return l->items[i];
    return NULL;
}

void comp_list_free(comp_list_t *l)
{
    for (size_t i = 0; i < l->count; i++)
        component_free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

void strlist_push(char ***arr, size_t *n, const char *s)
{
    *arr = xrealloc(*arr, (*n + 1) * sizeof **arr);
    (*arr)[*n] = xstrdup(s);
    (*n)++;
}

void strlist_free(char **arr, size_t n)
{
    for (size_t i = 0; i < n; i++)
        free(arr[i]);
    free(arr);
}

const char *comp_type_string(comp_type_t t)
{
    switch (t) {
    case CT_APPLICATION: return "application";
    case CT_LIBRARY:     return "library";
    case CT_DATA:        return "data";
    case CT_FILE:        return "file";
    }
    return "library";
}
