#ifndef SBOM_CYCLONEDX_H
#define SBOM_CYCLONEDX_H

#include <stdio.h>

#include "model.h"

typedef struct {
    const char *timestamp;      /* metadata.timestamp; omitted when NULL/empty */
    const char *serial_number;  /* full "urn:uuid:..."; omitted when NULL/empty */
    const char *tool_name;
    const char *tool_version;
} sbom_options_t;

/* Emit a CycloneDX 1.7 JSON BOM for `l` (index 0 is the root, if any) to out.
   Returns 0. */
int cyclonedx_write(FILE *out, const comp_list_t *l, const sbom_options_t *opt);

#endif
