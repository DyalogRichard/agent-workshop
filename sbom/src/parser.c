#include "parser.h"
#include "platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void rtrim(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t'))
        s[--n] = '\0';
}

static int valid_id(const char *s)
{
    if (*s == '\0')
        return 0;
    for (const char *p = s; *p; p++) {
        char c = *p;
        int ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                 (c >= '0' && c <= '9') || c == '-' || c == '_';
        if (!ok)
            return 0;
    }
    return 1;
}

static int assign_str(char **field, const char *kw, const char *val,
                      const char *id, char *err, size_t errsz)
{
    if (*field) {
        snprintf(err, errsz,
                 "component '%s': keyword '%s' specified more than once", id, kw);
        return 1;
    }
    *field = xstrdup(val);
    return 0;
}

static void parse_used_by(component_t *c, const char *val)
{
    const char *p = val;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == ',')
            p++;
        if (!*p)
            break;
        const char *start = p;
        while (*p && *p != ',')
            p++;
        const char *end = p;
        while (end > start && (end[-1] == ' ' || end[-1] == '\t'))
            end--;
        size_t len = (size_t)(end - start);
        char *tok = xmalloc(len + 1);
        memcpy(tok, start, len);
        tok[len] = '\0';
        strlist_push(&c->used_by, &c->used_by_count, tok);
        free(tok);
    }
}

static int set_field(component_t *c, const char *kw, const char *val,
                     char *err, size_t errsz)
{
    if (strcmp(kw, "type") == 0) {
        if (c->has_type) {
            snprintf(err, errsz,
                     "component '%s': keyword 'type' specified more than once",
                     c->id);
            return 1;
        }
        if (strcmp(val, "A") == 0)
            c->type = CT_APPLICATION;
        else if (strcmp(val, "L") == 0)
            c->type = CT_LIBRARY;
        else if (strcmp(val, "D") == 0)
            c->type = CT_DATA;
        else if (strcmp(val, "F") == 0)
            c->type = CT_FILE;
        else {
            snprintf(err, errsz,
                     "component '%s': invalid type '%s' (want A, L, D or F)",
                     c->id, val);
            return 1;
        }
        c->has_type = 1;
        return 0;
    }
    if (strcmp(kw, "publisher") == 0)
        return assign_str(&c->publisher, kw, val, c->id, err, errsz);
    if (strcmp(kw, "name") == 0)
        return assign_str(&c->name, kw, val, c->id, err, errsz);
    if (strcmp(kw, "sort-as") == 0)
        return assign_str(&c->sort_as, kw, val, c->id, err, errsz);
    if (strcmp(kw, "version") == 0)
        return assign_str(&c->version, kw, val, c->id, err, errsz);
    if (strcmp(kw, "description") == 0)
        return assign_str(&c->description, kw, val, c->id, err, errsz);
    if (strcmp(kw, "licence-text") == 0)
        return assign_str(&c->licence_text, kw, val, c->id, err, errsz);
    if (strcmp(kw, "licence-id") == 0)
        return assign_str(&c->licence_id, kw, val, c->id, err, errsz);
    if (strcmp(kw, "licence-expression") == 0)
        return assign_str(&c->licence_expression, kw, val, c->id, err, errsz);
    if (strcmp(kw, "licence-url") == 0)
        return assign_str(&c->licence_url, kw, val, c->id, err, errsz);
    if (strcmp(kw, "licence-file") == 0)
        return assign_str(&c->licence_file, kw, val, c->id, err, errsz);
    if (strcmp(kw, "copyright") == 0)
        return assign_str(&c->copyright, kw, val, c->id, err, errsz);
    if (strcmp(kw, "cpe") == 0)
        return assign_str(&c->cpe, kw, val, c->id, err, errsz);
    if (strcmp(kw, "purl") == 0)
        return assign_str(&c->purl, kw, val, c->id, err, errsz);
    if (strcmp(kw, "notices") == 0)
        return assign_str(&c->notices, kw, val, c->id, err, errsz);
    if (strcmp(kw, "website") == 0)
        return assign_str(&c->website, kw, val, c->id, err, errsz);
    if (strcmp(kw, "used-by") == 0) {
        if (c->used_by_count > 0) {
            snprintf(err, errsz,
                     "component '%s': keyword 'used-by' specified more than once",
                     c->id);
            return 1;
        }
        parse_used_by(c, val);
        return 0;
    }
    snprintf(err, errsz, "component '%s': unknown keyword '%s'", c->id, kw);
    return 1;
}

static int finalize(component_t **cur, comp_list_t *out, char *err, size_t errsz)
{
    component_t *c = *cur;
    if (!c)
        return 0;
    *cur = NULL;

    const char *msg = NULL;
    int lc = (c->licence_text ? 1 : 0) + (c->licence_id ? 1 : 0) +
             (c->licence_expression ? 1 : 0);
    if (!c->has_type)
        msg = "missing required 'type'";
    else if (!c->name)
        msg = "missing required 'name'";
    else if (lc > 1)
        msg = "only one of licence-text, licence-id or licence-expression may be set";
    else if (c->licence_url && !c->licence_text)
        msg = "licence-url is valid only with licence-text";

    if (msg) {
        snprintf(err, errsz, "component '%s': %s", c->id, msg);
        component_free(c);
        return 1;
    }
    if (comp_list_find(out, c->id)) {
        snprintf(err, errsz, "duplicate component id '%s'", c->id);
        component_free(c);
        return 1;
    }
    comp_list_push(out, c);
    return 0;
}

int parse(const logical_lines_t *ll, char dcode, comp_list_t *out,
          char *err, size_t errsz)
{
    comp_list_init(out);
    long section = 0;
    int skipping = 0;
    component_t *cur = NULL;
    char *work = NULL;

    for (size_t i = 0; i < ll->count; i++) {
        work = xstrdup(ll->lines[i]);
        char *p = work;
        while (*p == ' ' || *p == '\t')
            p++;

        if (*p == '%') {
            if (finalize(&cur, out, err, errsz))
                goto fail;
            skipping = 0;
            p++;
            while (*p == ' ' || *p == '\t')
                p++;
            char *endp;
            long s = strtol(p, &endp, 10);
            if (endp == p) {
                snprintf(err, errsz, "malformed section line '%s'", ll->lines[i]);
                goto fail;
            }
            section = s;
        } else if (*p == '>') {
            if (finalize(&cur, out, err, errsz))
                goto fail;
            p++;
            char *qual = NULL;
            if (*p == '[') {
                char *e = strchr(p, ']');
                if (!e) {
                    snprintf(err, errsz, "malformed qualifier in '%s'", ll->lines[i]);
                    goto fail;
                }
                *e = '\0';
                qual = p + 1;
                p = e + 1;
            }
            while (*p == ' ' || *p == '\t')
                p++;
            rtrim(p);
            if (!valid_id(p)) {
                snprintf(err, errsz, "invalid component id '%s'", p);
                goto fail;
            }
            if (!platform_match(qual, dcode)) {
                skipping = 1;
                cur = NULL;
            } else {
                cur = component_new();
                cur->id = xstrdup(p);
                cur->section = section;
                skipping = 0;
            }
        } else if (!skipping) {
            if (!cur) {
                snprintf(err, errsz,
                         "keyword line before any component: '%s'", ll->lines[i]);
                goto fail;
            }
            char *colon = strchr(p, ':');
            if (!colon) {
                snprintf(err, errsz, "missing ':' in line '%s'", ll->lines[i]);
                goto fail;
            }
            *colon = '\0';
            char *val = colon + 1;
            char *left = p;
            char *qual = NULL;
            char *lb = strchr(left, '[');
            if (lb) {
                char *rb = strchr(lb, ']');
                if (!rb) {
                    snprintf(err, errsz, "malformed qualifier in '%s'", ll->lines[i]);
                    goto fail;
                }
                *lb = '\0';
                *rb = '\0';
                qual = lb + 1;
            }
            rtrim(left);
            while (*val == ' ' || *val == '\t')
                val++;
            rtrim(val);
            if (platform_match(qual, dcode) && *val != '\0') {
                if (set_field(cur, left, val, err, errsz))
                    goto fail;
            }
        }

        free(work);
        work = NULL;
    }

    return finalize(&cur, out, err, errsz);

fail:
    component_free(cur);
    free(work);
    return 1;
}
