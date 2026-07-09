#include "lexer.h"
#include "model.h"

#include <stdlib.h>
#include <string.h>

static int is_blank_or_comment(const char *s)
{
    while (*s == ' ' || *s == '\t')
        s++;
    return *s == '\0' || *s == '#';
}

static void ll_push(logical_lines_t *out, char *line)
{
    if (out->count == out->cap) {
        out->cap = out->cap ? out->cap * 2 : 32;
        out->lines = xrealloc(out->lines, out->cap * sizeof *out->lines);
    }
    out->lines[out->count++] = line;
}

void lex(const char *input, logical_lines_t *out)
{
    out->lines = NULL;
    out->count = 0;
    out->cap = 0;

    /* Split into physical lines (trailing '\r' stripped). */
    char **phys = NULL;
    size_t pn = 0, pcap = 0;
    size_t start = 0;
    for (size_t k = 0;; k++) {
        if (input[k] == '\0' || input[k] == '\n') {
            size_t len = k - start;
            if (len > 0 && input[start + len - 1] == '\r')
                len--;
            char *line = xmalloc(len + 1);
            memcpy(line, input + start, len);
            line[len] = '\0';
            if (pn == pcap) {
                pcap = pcap ? pcap * 2 : 64;
                phys = xrealloc(phys, pcap * sizeof *phys);
            }
            phys[pn++] = line;
            start = k + 1;
            if (input[k] == '\0')
                break;
        }
    }

    /* Assemble logical lines with backslash continuation. */
    size_t j = 0;
    while (j < pn) {
        size_t cap = 64, len = 0;
        char *buf = xmalloc(cap);
        buf[0] = '\0';
        int first = 1;
        while (j < pn) {
            const char *seg = phys[j];
            if (!first)
                while (*seg == ' ' || *seg == '\t')
                    seg++;
            size_t slen = strlen(seg);
            int cont = slen > 0 && seg[slen - 1] == '\\';
            size_t clen = cont ? slen - 1 : slen;
            if (len + clen + 1 > cap) {
                while (len + clen + 1 > cap)
                    cap *= 2;
                buf = xrealloc(buf, cap);
            }
            memcpy(buf + len, seg, clen);
            len += clen;
            buf[len] = '\0';
            j++;
            first = 0;
            if (!cont)
                break;
        }
        if (is_blank_or_comment(buf))
            free(buf);
        else
            ll_push(out, buf);
    }

    for (size_t k = 0; k < pn; k++)
        free(phys[k]);
    free(phys);
}

void logical_lines_free(logical_lines_t *out)
{
    for (size_t i = 0; i < out->count; i++)
        free(out->lines[i]);
    free(out->lines);
    out->lines = NULL;
    out->count = 0;
    out->cap = 0;
}

int utf8_valid(const char *buf, size_t n)
{
    const unsigned char *p = (const unsigned char *)buf;
    size_t i = 0;
    while (i < n) {
        unsigned char c = p[i];
        size_t extra;
        unsigned int cp;
        if (c < 0x80) {
            i++;
            continue;
        } else if ((c & 0xE0) == 0xC0) {
            extra = 1;
            cp = c & 0x1Fu;
        } else if ((c & 0xF0) == 0xE0) {
            extra = 2;
            cp = c & 0x0Fu;
        } else if ((c & 0xF8) == 0xF0) {
            extra = 3;
            cp = c & 0x07u;
        } else {
            return 0;
        }
        if (i + extra >= n)
            return 0;
        for (size_t k = 1; k <= extra; k++) {
            unsigned char cc = p[i + k];
            if ((cc & 0xC0) != 0x80)
                return 0;
            cp = (cp << 6) | (cc & 0x3Fu);
        }
        /* Reject overlong encodings, surrogates and out-of-range code points. */
        if (extra == 1 && cp < 0x80u)
            return 0;
        if (extra == 2 && cp < 0x800u)
            return 0;
        if (extra == 3 && cp < 0x10000u)
            return 0;
        if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
            return 0;
        i += extra + 1;
    }
    return 1;
}
