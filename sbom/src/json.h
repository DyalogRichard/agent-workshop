#ifndef SBOM_JSON_H
#define SBOM_JSON_H

#include <stdio.h>

/* Minimal JSON DOM with insertion-ordered objects, used to build the BOM before
   emitting it. A single pretty-printer keeps commas, indentation and string
   escaping correct and centralised. */
typedef struct jnode jnode;

jnode *jobj(void);
jnode *jarr(void);
jnode *jstr(const char *s);   /* copies s */
jnode *jint(long v);

void jobj_add(jnode *o, const char *key, jnode *val);
void jarr_add(jnode *a, jnode *val);

/* Pretty-print n (2-space indent) followed by a trailing newline. */
void jwrite(FILE *f, const jnode *n);
void jfree(jnode *n);

#endif
