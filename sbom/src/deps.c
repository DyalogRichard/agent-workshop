#include "deps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ascii_casecmp(const char *a, const char *b)
{
    for (;;) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z')
            ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z')
            cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb)
            return (int)ca - (int)cb;
        if (ca == '\0')
            return 0;
    }
}

static const char *sort_key(const component_t *c)
{
    return c->sort_as ? c->sort_as : c->name;
}

static int cmp_component(const void *pa, const void *pb)
{
    const component_t *a = *(component_t *const *)pa;
    const component_t *b = *(component_t *const *)pb;
    if (a->section != b->section)
        return a->section < b->section ? -1 : 1;
    int r = ascii_casecmp(sort_key(a), sort_key(b));
    if (r)
        return r;
    r = strcmp(sort_key(a), sort_key(b));
    if (r)
        return r;
    return strcmp(a->id, b->id);
}

void deps_process(comp_list_t *l)
{
    if (l->count > 1)
        qsort(l->items, l->count, sizeof *l->items, cmp_component);

    /* Iterate users in sorted order so each depends_on list is deterministic. */
    for (size_t i = 0; i < l->count; i++) {
        component_t *user = l->items[i];
        for (size_t k = 0; k < user->used_by_count; k++) {
            const char *target_id = user->used_by[k];
            component_t *target = comp_list_find(l, target_id);
            if (!target) {
                fprintf(stderr,
                        "sbom: warning: '%s' is used-by unknown component '%s'; "
                        "dependency dropped\n",
                        user->id, target_id);
                continue;
            }
            strlist_push(&target->depends_on, &target->depends_on_count, user->id);
        }
    }
}
