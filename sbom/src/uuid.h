#ifndef SBOM_UUID_H
#define SBOM_UUID_H

#include <stddef.h>

/* Write a random RFC 4122 version-4 UUID as "urn:uuid:<uuid>" into buf
   (needs at least 46 bytes). Returns 0 on success. */
int uuid_generate_urn(char *buf, size_t bufsz);

/* Normalise a user-supplied value (a bare UUID or a full "urn:uuid:..." form),
   lower-casing it and validating it against the CycloneDX serialNumber pattern.
   On success writes "urn:uuid:<uuid>" into buf and returns 0; returns non-zero
   if the value is not a canonical lowercase-hex UUID. */
int uuid_normalise_urn(const char *in, char *buf, size_t bufsz);

#endif
