#ifndef SBOM_PLATFORM_H
#define SBOM_PLATFORM_H

/* Decide whether a definition carrying qualifier `qual` is processed for the
   command-line platform code `dcode`.

   qual : NULL for no brackets at all; otherwise a string of uppercase letters
          which may be empty ("" for a literal "[]").
   dcode: '\0' when no -D was given; otherwise a single uppercase letter.

   - no qualifier      -> always processed;
   - no -D given        -> always processed;
   - otherwise          -> processed iff dcode is one of qual's letters
                           (so "[]" is never processed when -D is given). */
int platform_match(const char *qual, char dcode);

#endif
