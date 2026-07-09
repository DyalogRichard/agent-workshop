#ifndef SBOM_LEXER_H
#define SBOM_LEXER_H

#include <stddef.h>

/* Content logical lines assembled from an input buffer. Blank and comment
   logical lines are already removed. */
typedef struct {
    char **lines;
    size_t count;
    size_t cap;
} logical_lines_t;

/* Assemble logical lines from a NUL-terminated input buffer:
   - physical lines split on '\n', trailing '\r' stripped (CRLF tolerated);
   - a physical line ending in '\' continues onto the next, with the '\' and the
     newline removed and the continuation physical line left-trimmed before the
     join (no separator inserted);
   - a logical line that is empty or whose first non-space character is '#' is
     dropped. */
void lex(const char *input, logical_lines_t *out);
void logical_lines_free(logical_lines_t *out);

/* Return 1 if the first n bytes of buf are well-formed UTF-8, else 0. */
int utf8_valid(const char *buf, size_t n);

#endif
