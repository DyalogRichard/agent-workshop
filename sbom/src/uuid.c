#include "uuid.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>

static int fill_random(unsigned char *b, size_t n)
{
    size_t got = 0;
    while (got < n) {
        ssize_t r = getrandom(b + got, n - got, 0);
        if (r < 0)
            break;
        got += (size_t)r;
    }
    if (got == n)
        return 0;

    FILE *f = fopen("/dev/urandom", "rb");
    if (!f)
        return 1;
    size_t r = fread(b, 1, n, f);
    fclose(f);
    return r == n ? 0 : 1;
}

int uuid_generate_urn(char *buf, size_t bufsz)
{
    unsigned char b[16];
    if (fill_random(b, sizeof b))
        return 1;
    b[6] = (unsigned char)((b[6] & 0x0F) | 0x40); /* version 4 */
    b[8] = (unsigned char)((b[8] & 0x3F) | 0x80); /* variant 1 */

    static const char hex[] = "0123456789abcdef";
    char u[37];
    int p = 0;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10)
            u[p++] = '-';
        u[p++] = hex[b[i] >> 4];
        u[p++] = hex[b[i] & 0x0F];
    }
    u[p] = '\0';
    snprintf(buf, bufsz, "urn:uuid:%s", u);
    return 0;
}

static int valid_uuid36(const char *s)
{
    if (strlen(s) != 36)
        return 0;
    for (int i = 0; i < 36; i++) {
        char c = s[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-')
                return 0;
        } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return 0;
        }
    }
    return 1;
}

int uuid_normalise_urn(const char *in, char *buf, size_t bufsz)
{
    size_t n = strlen(in);
    char *low = xmalloc(n + 1);
    for (size_t i = 0; i < n; i++) {
        char c = in[i];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        low[i] = c;
    }
    low[n] = '\0';

    const char *u = low;
    if (strncmp(low, "urn:uuid:", 9) == 0)
        u = low + 9;

    int ok = valid_uuid36(u);
    if (ok)
        snprintf(buf, bufsz, "urn:uuid:%s", u);
    free(low);
    return ok ? 0 : 1;
}
