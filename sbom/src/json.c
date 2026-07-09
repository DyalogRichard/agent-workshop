#include "json.h"
#include "model.h"

#include <stdlib.h>
#include <string.h>

enum { J_OBJ, J_ARR, J_STR, J_INT };

struct jnode {
    int kind;
    char **keys;
    jnode **vals;
    size_t n;
    size_t cap;
    char *str;
    long inum;
};

static jnode *jnew(int kind)
{
    jnode *n = xmalloc(sizeof *n);
    memset(n, 0, sizeof *n);
    n->kind = kind;
    return n;
}

jnode *jobj(void) { return jnew(J_OBJ); }
jnode *jarr(void) { return jnew(J_ARR); }

jnode *jstr(const char *s)
{
    jnode *n = jnew(J_STR);
    n->str = xstrdup(s);
    return n;
}

jnode *jint(long v)
{
    jnode *n = jnew(J_INT);
    n->inum = v;
    return n;
}

static void grow(jnode *n)
{
    if (n->n == n->cap) {
        n->cap = n->cap ? n->cap * 2 : 8;
        n->vals = xrealloc(n->vals, n->cap * sizeof *n->vals);
        if (n->kind == J_OBJ)
            n->keys = xrealloc(n->keys, n->cap * sizeof *n->keys);
    }
}

void jobj_add(jnode *o, const char *key, jnode *val)
{
    grow(o);
    o->keys[o->n] = xstrdup(key);
    o->vals[o->n] = val;
    o->n++;
}

void jarr_add(jnode *a, jnode *val)
{
    grow(a);
    a->vals[a->n] = val;
    a->n++;
}

static void write_string(FILE *f, const char *s)
{
    fputc('"', f);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        switch (c) {
        case '"':  fputs("\\\"", f); break;
        case '\\': fputs("\\\\", f); break;
        case '\n': fputs("\\n", f); break;
        case '\r': fputs("\\r", f); break;
        case '\t': fputs("\\t", f); break;
        case '\b': fputs("\\b", f); break;
        case '\f': fputs("\\f", f); break;
        default:
            if (c < 0x20)
                fprintf(f, "\\u%04x", (unsigned)c);
            else
                fputc((int)c, f);
        }
    }
    fputc('"', f);
}

static void indent(FILE *f, int d)
{
    for (int i = 0; i < d; i++)
        fputs("  ", f);
}

static void wr(FILE *f, const jnode *n, int d)
{
    switch (n->kind) {
    case J_STR:
        write_string(f, n->str);
        break;
    case J_INT:
        fprintf(f, "%ld", n->inum);
        break;
    case J_ARR:
        if (n->n == 0) {
            fputs("[]", f);
            break;
        }
        fputs("[\n", f);
        for (size_t i = 0; i < n->n; i++) {
            indent(f, d + 1);
            wr(f, n->vals[i], d + 1);
            if (i + 1 < n->n)
                fputc(',', f);
            fputc('\n', f);
        }
        indent(f, d);
        fputc(']', f);
        break;
    case J_OBJ:
        if (n->n == 0) {
            fputs("{}", f);
            break;
        }
        fputs("{\n", f);
        for (size_t i = 0; i < n->n; i++) {
            indent(f, d + 1);
            write_string(f, n->keys[i]);
            fputs(": ", f);
            wr(f, n->vals[i], d + 1);
            if (i + 1 < n->n)
                fputc(',', f);
            fputc('\n', f);
        }
        indent(f, d);
        fputc('}', f);
        break;
    }
}

void jwrite(FILE *f, const jnode *n)
{
    wr(f, n, 0);
    fputc('\n', f);
}

void jfree(jnode *n)
{
    if (!n)
        return;
    for (size_t i = 0; i < n->n; i++) {
        if (n->keys)
            free(n->keys[i]);
        jfree(n->vals[i]);
    }
    free(n->keys);
    free(n->vals);
    free(n->str);
    free(n);
}
