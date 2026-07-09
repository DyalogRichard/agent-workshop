#include "cyclonedx.h"
#include "deps.h"
#include "lexer.h"
#include "model.h"
#include "parser.h"
#include "uuid.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define TOOL_NAME "sbom"
#define TOOL_VERSION "0.1.0"

static void usage(FILE *f)
{
    fprintf(f,
        "Usage: sbom [-D PLATFORM-CODE] [-o OUTPUT.json] [-T TIMESTAMP]\n"
        "            [-U UUID] [-t sbom] [-h] INPUTFILE.txt\n"
        "\n"
        "  -D CODE   process only definitions for platform CODE (one uppercase\n"
        "            letter); without -D every definition is processed\n"
        "  -o FILE   write the SBOM to FILE instead of stdout\n"
        "  -T TIME   metadata timestamp (default: current UTC time)\n"
        "  -U UUID   serialNumber UUID (default: randomly generated)\n"
        "  -t TYPE   output type; only 'sbom' is supported (the default)\n"
        "  -h        show this help and exit\n");
}

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long sz = ftell(f);
    if (sz < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    size_t n = (size_t)sz;
    char *buf = xmalloc(n + 1);
    size_t got = fread(buf, 1, n, f);
    fclose(f);
    buf[got] = '\0';
    *len = got;
    return buf;
}

int main(int argc, char **argv)
{
    const char *oarg = NULL, *targ = NULL, *uarg = NULL, *tsarg = NULL;
    char dcode = '\0';

    int ch;
    while ((ch = getopt(argc, argv, "D:o:T:U:t:h")) != -1) {
        switch (ch) {
        case 'D':
            if (strlen(optarg) != 1 || optarg[0] < 'A' || optarg[0] > 'Z') {
                fprintf(stderr, "sbom: -D expects one uppercase letter\n");
                return 2;
            }
            dcode = optarg[0];
            break;
        case 'o': oarg = optarg; break;
        case 'T': tsarg = optarg; break;
        case 'U': uarg = optarg; break;
        case 't': targ = optarg; break;
        case 'h': usage(stdout); return 0;
        default: usage(stderr); return 2;
        }
    }

    if (targ && strcmp(targ, "sbom") != 0) {
        fprintf(stderr, "sbom: output type '%s' not supported in this build\n", targ);
        return 2;
    }
    if (optind >= argc) {
        fprintf(stderr, "sbom: no input file given\n");
        usage(stderr);
        return 2;
    }
    if (optind < argc - 1) {
        fprintf(stderr, "sbom: too many arguments\n");
        usage(stderr);
        return 2;
    }
    const char *input_path = argv[optind];

    size_t len = 0;
    char *input = read_file(input_path, &len);
    if (!input) {
        fprintf(stderr, "sbom: cannot read '%s'\n", input_path);
        return 1;
    }
    if (!utf8_valid(input, len)) {
        fprintf(stderr, "sbom: '%s' is not valid UTF-8\n", input_path);
        free(input);
        return 1;
    }

    logical_lines_t ll;
    lex(input, &ll);
    free(input);

    comp_list_t list;
    char err[512];
    if (parse(&ll, dcode, &list, err, sizeof err)) {
        fprintf(stderr, "sbom: %s\n", err);
        logical_lines_free(&ll);
        comp_list_free(&list);
        return 1;
    }
    logical_lines_free(&ll);

    deps_process(&list);

    char serial[64];
    if (uarg) {
        if (uuid_normalise_urn(uarg, serial, sizeof serial)) {
            fprintf(stderr,
                    "sbom: invalid -U value '%s' (want an RFC 4122 UUID)\n", uarg);
            comp_list_free(&list);
            return 1;
        }
    } else if (uuid_generate_urn(serial, sizeof serial)) {
        fprintf(stderr, "sbom: could not generate a UUID\n");
        comp_list_free(&list);
        return 1;
    }

    char tsbuf[32];
    const char *timestamp = tsarg;
    if (!timestamp) {
        time_t now = time(NULL);
        struct tm tmv;
        gmtime_r(&now, &tmv);
        strftime(tsbuf, sizeof tsbuf, "%Y-%m-%dT%H:%M:%SZ", &tmv);
        timestamp = tsbuf;
    }

    FILE *out = stdout;
    if (oarg) {
        out = fopen(oarg, "wb");
        if (!out) {
            fprintf(stderr, "sbom: cannot write '%s'\n", oarg);
            comp_list_free(&list);
            return 1;
        }
    }

    sbom_options_t opt = {
        .timestamp = timestamp,
        .serial_number = serial,
        .tool_name = TOOL_NAME,
        .tool_version = TOOL_VERSION,
    };
    cyclonedx_write(out, &list, &opt);

    if (out != stdout)
        fclose(out);
    comp_list_free(&list);
    return 0;
}
