#ifndef SBOM_PARSER_H
#define SBOM_PARSER_H

#include "lexer.h"
#include "model.h"

#include <stddef.h>

/* Parse content logical lines into components filtered for platform code
   `dcode` ('\0' means no -D). Initialises `out`. Returns 0 on success; on the
   first error returns non-zero and writes a message into err (size errsz). */
int parse(const logical_lines_t *ll, char dcode, comp_list_t *out,
          char *err, size_t errsz);

#endif
