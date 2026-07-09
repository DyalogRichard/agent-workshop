# Plan: `sbom` - a C generator for CycloneDX 1.7 SBOM files

## Context

Dyalog needs a small, dependency-free C program that reads one plain-text database
file describing a product's components and emits a CycloneDX 1.7 SBOM in JSON.
The program consumes only the text file: it does not inspect product sources or
binaries. The generated SBOM is committed to the Dyalog SVN repository alongside a
separately-generated third-party licence document.

The input format is defined by `/workspace/supplied-files/Usage.md`; a complete,
real-world sample is `/workspace/supplied-files/dyalog-21.0.txt` (the Dyalog v21.0
inventory). The output format is CycloneDX 1.7, pinned to the schema files in the
`CycloneDX/specification` repository.

This is the first C code in this repository, so the plan also establishes the C
build and test layout. Work follows the repository's red/green TDD workflow
(`CLAUDE.md`): tests first and shown to fail, STOP for review, then implement to
green.

Key facts verified live against the environment and the pinned schema:

- Toolchain: `gcc` 12.2, GNU Make 4.3, `gcc -fanalyzer` available, Python 3.11,
  `pip3` 23.0, `jq` 1.6. Absent: clang, cmake, cppcheck, clang-tidy, valgrind,
  and the Python `jsonschema`/`referencing` modules (one `pip install`).
- Network reachable; the three pinned schema URLs return 301 (`http` to `https`) then
  200. This matters only for the one-time fetch: the schemas are vendored under
  `sbom/schema/` and keyed by `$id`, so validation is offline and
  reachability-independent thereafter.
- `bom-1.7.schema.json`: `$id` `http://cyclonedx.org/schema/bom-1.7.schema.json`,
  JSON Schema draft-07, top-level `required` = `["bomFormat","specVersion"]`,
  `bomFormat` enum `["CycloneDX"]`, `version` default `1`.
- `component.type` enum includes `application`, `library`, `data`, `file`
  (so the input's A/L/D/F all map directly). `component` required = `type`,`name`.
- `externalReference.type` enum includes `website` and `advisories`.
- `spdx.schema.json` `$id` `http://cyclonedx.org/schema/spdx.schema.json`;
  `jsf-0.82.schema.json` `$id` `http://cyclonedx.org/schema/jsf-0.82.schema.json`.
  Relative `$ref`s in the BOM schema resolve against `http://cyclonedx.org/schema/`,
  matching those `$id`s exactly, so an offline validator keyed on `$id` resolves.
- All 12 SPDX IDs used in the sample plus `PCRE2-exception` are in the pinned
  `spdx.schema.json` enum (811 IDs), so the sample validates against the real spec.

## Scope

Goals:

- A `sbom` binary that parses one input `.txt` file and writes a valid CycloneDX
  1.7 JSON BOM to stdout or to a file (`-o`).
- Command-line surface as documented in `Usage.md` for the SBOM path:
  `sbom [-D PLATFORM-CODE] [-o OUT.json] [-T TIMESTAMP] [-U UUID] [-t sbom] [-h] INPUT.txt`.
- A test suite that proves the generated CycloneDX output is legitimate (schema
  validation against the pinned 1.7 schema plus referential-integrity and semantic
  checks), across platform variants and edge cases.

Non-goals (explicitly out of scope for this deliverable):

- The `-t licences` (docx/markdown), `-t hierarchy`, and `-t csv` output modes.
  The CLI accepts `-t sbom` (the default) and rejects the others with a clear
  "output type not supported in this build" message. `licence-file` input is
  therefore unused here (it feeds the licences document only).
- The product-side makefile that drives per-platform builds inside Dyalog SVN. Our
  Makefile builds and tests the tool only.
- No third-party C or JSON libraries: the JSON is emitted by hand.

## Input format (parsed grammar)

Line model, applied in order:

1. Physical lines are read (LF or CRLF). A physical line whose raw content ends in
   `\` is joined to the following physical line to form one logical line. The `\` and
   the newline are removed, and each continuation physical line (lines 2..n of a
   logical line) is left-trimmed before joining so its leading indentation is not
   treated as content (see D2). The join inserts no separator of its own.
2. A logical line that is empty, or whose first non-space character is `#`, is
   ignored (comment/blank). Comment detection is at the logical-line level.

Structural lines (token adjacency matches the sample exactly; not a
whitespace-delimited tokeniser):

- `% N` starts numbered section `N` (integer), with a space after `%`. Subsequent
  components belong to that section until the next `%`. Components before any `%`
  default to section 0.
- Component header: `>`, then an optional `[QUAL]` immediately after `>` with no
  intervening space, then one or more spaces, then `component-ID` (for example
  `>[W] dyaedit`, `> dyalog`, `>[] unixodbc`). `component-ID` matches `[A-Za-z0-9_-]+`
  and must be unique among processed components.
- Keyword line: `keyword`, then an optional `[QUAL]` immediately after the keyword
  with no intervening space, then `:` with no preceding space, then the value (for
  example `type: A`, `used-by[W]: dyalog, dyalogrt`). The value is everything after
  the first `:`, with leading whitespace stripped (per D2).

Platform qualifier `[QUAL]` is zero or more uppercase letters, in three distinct cases:

- No qualifier (no brackets at all): always processed, for any `-D` and for none.
- Empty `[]`: processed only when no `-D` is given.
- Non-empty `[LETTERS]`: processed when `-D` matches one of `LETTERS`, or when no `-D`
  is given.

Keywords (all optional unless noted; an empty value equals no definition):

`type` (required, A/L/D/F), `publisher`, `name` (required), `sort-as`, `version`,
`description`, `licence-text`, `licence-id`, `licence-expression`, `licence-url`,
`licence-file`, `copyright`, `cpe`, `purl`, `notices`, `website`, `used-by`.
Only one of `licence-text` / `licence-id` / `licence-expression` per component;
`licence-url` is valid only with `licence-text`.

`used-by` is a comma-separated list of component-IDs that use this component. This
is the inverse of a CycloneDX dependency: `C used-by X` means `X dependsOn C`.

## Output mapping (input -> CycloneDX 1.7)

Top-level document:

```
{
  "$schema": "http://cyclonedx.org/schema/bom-1.7.schema.json",
  "bomFormat": "CycloneDX",
  "specVersion": "1.7",
  "serialNumber": "urn:uuid:<v4>",        // -U value, else generated
  "version": 1,
  "metadata": {
    "timestamp": "<ISO-8601>",            // -T value, else current UTC time
    "tools": { "components": [ { "type": "application", "name": "sbom", "version": "<tool-version>" } ] },
    "component": { <root component> }     // the first component after sorting
  },
  "components": [ <every non-root component, sorted> ],
  "dependencies": [ { "ref": "<id>", "dependsOn": [ "<id>", ... ] }, ... ]
}
```

Per-component field mapping:

| Input | CycloneDX field |
|---|---|
| component-ID | `bom-ref` |
| `type` A/L/D/F | `type` application / library / data / file |
| `name` | `name` |
| `publisher` | `publisher` |
| `version` | `version` (emitted verbatim, including `__SVN__` placeholders; SVN keyword expansion happens in the out-of-scope product build) |
| `description` | `description` |
| `copyright` | `copyright` |
| `cpe` | `cpe` |
| `purl` | `purl` |
| `licence-id` | `licenses: [ { "license": { "id": <v> } } ]` |
| `licence-expression` | `licenses: [ { "expression": <v> } ]` |
| `licence-text` (+ `licence-url`) | `licenses: [ { "license": { "name": <text> (, "url": <url>) } } ]` |
| `website` | `externalReferences: [ { "type": "website", "url": <v> } ]` |
| `notices` | `externalReferences: [ { "type": "advisories", "url": <v> } ]` (D3) |
| `sort-as` | sort key only, not emitted |
| `licence-file` | ignored in SBOM mode |

Dependency graph: for every processed component `C` and every id `X` in `C.used-by`,
record edge `X dependsOn C`. Emit one `dependencies` entry per processed component
(root included), keyed by its `bom-ref`, with `dependsOn` listing the components it
uses. The root (`metadata.component`) is not repeated in `components[]` but its
`bom-ref` is a valid dependency target.

## Semantic rules

- Sorting: components are ordered by `(section number ascending, sort-key ascending)`
  where sort-key is `sort-as` if present else `name`. Comparison is
  locale-independent, case-insensitive with a case-sensitive then bom-ref tie-break,
  and stable. The globally first component after sorting is the root. `components[]`
  and `dependencies[]` follow this order (root first in `dependencies`).
- Root: exactly one root when at least one component is processed. Zero components is
  valid and yields a BOM with empty `components`/`dependencies` and no
  `metadata.component`.
- Referential integrity: dependency edges are only emitted between components present
  after platform filtering. An edge whose target is absent (filtered out or never
  defined) is dropped with a stderr warning (D7), keeping the output schema-valid and
  free of dangling refs.
- Licence `oneOf`: `licenses` is either a single `{expression}` element or a list of
  `{license}` elements. The two forms are never mixed for one component.
- Licence input constraints are enforced on input, not only on output: at most one of
  `licence-text`/`licence-id`/`licence-expression` per component, and `licence-url`
  only alongside `licence-text`. A violation is a fatal error naming the component
  (consistent with D1's stance on ambiguous input), not a silent precedence choice.
- UTF-8: input is validated as UTF-8 on read; an invalid byte sequence is a fatal
  error (Phase 8), so the output is guaranteed valid UTF-8 (L1) regardless of input.
- JSON safety: on output, strings are escaped for `"`, `\`, and control characters
  below 0x20 (`\n`, `\t`, `\r`, `\uXXXX`); well-formed bytes at or above 0x20 pass
  through as UTF-8. This matters for real values such as the Dracula description `"The
  most famous theme ever created".` which contains embedded double quotes.

## Architecture and files

New tool directory `sbom/` (kept separate from the repository's Python workshop app):

```
sbom/
  Makefile
  requirements-dev.txt          # pytest, jsonschema, referencing (for tests)
  src/
    main.c        # CLI parsing, orchestration, file/stdout I/O
    lexer.{c,h}   # physical -> logical lines; continuation; comment/blank filter
    parser.{c,h}  # sections, component headers, keyword lines -> raw model (+ qualifiers)
    platform.{c,h}# qualifier parse + match; keyword resolution for a given -D
    model.{c,h}   # component struct; dynamic string/array helpers; safe dup/append
    deps.{c,h}    # used-by inversion; root selection; sort; referential integrity
    json.{c,h}    # JSON string escaping + minimal pretty-printer
    cyclonedx.{c,h}# model -> CycloneDX 1.7 document via the json writer
    uuid.{c,h}    # RFC 4122 v4 UUID from getrandom()/ /dev/urandom
  tests/
    ctest.h                     # tiny assertion harness (no external dep)
    test_lexer.c test_parser.c test_platform.c
    test_deps.c test_json.c test_cyclonedx.c
    integration/                # pytest black-box tests over the built binary
      conftest.py validate.py
      test_cli.py test_schema_valid.py test_referential_integrity.py
      test_platform_variants.py test_golden.py
      fixtures/*.txt golden/*.json
  schema/
    bom-1.7.schema.json spdx.schema.json jsf-0.82.schema.json
    PINNED.txt                  # source URLs + commit SHA the schemas were pinned at
```

Build the sources as objects linked into both the `sbom` binary (via `main.c`) and
each C unit-test binary, so internal functions are unit-testable directly.

Reuse rather than reinvent: `getline(3)` for arbitrary-length physical lines,
`snprintf` for all formatting, `getrandom(2)` with a `/dev/urandom` fallback for the
UUID. No `strcpy`/`sprintf`/`gets`/`system` (the repository's `c-tech-debt` skill
flags these).

## Build and tooling

Makefile targets:

- `make` / `make sbom`: build the binary. `CC=gcc`, `-std=c11`,
  `-Wall -Wextra -Wconversion -Wshadow -Wpointer-arith -Wcast-qual
  -Wstrict-prototypes -Wformat=2 -Werror -O2`, plus `-MMD -MP` dependency files.
- `make test`: build and run the C unit-test binaries, then run `pytest` in
  `tests/integration`.
- `make asan`: rebuild with `-fsanitize=address,undefined -g -O1` and run the full
  suite under sanitizers.
- `make analyze`: `gcc -fanalyzer` over all sources (the only static analyser
  installed).
- `make clean`.

`.gitignore`: add `sbom/**/*.o`, `*.d`, the `sbom` binary, `__pycache__/`, `.venv/`.

Test prerequisites (documented in `requirements-dev.txt` and the tool README):
`python3 -m venv .venv && . .venv/bin/activate && pip install -r
sbom/requirements-dev.txt`. Schemas are vendored under `sbom/schema/` (pinned by
commit SHA) so validation is offline and reproducible after the initial fetch.

## Phasing (red/green increments)

Each phase: write tests and show them fail (RED), record test detail in
`docs/prs/<id>.md`, STOP for review, commit tests, implement to green (GREEN), run
the full suite plus `make analyze` and `make asan`, update `docs/prs/<id>.md`, STOP
for review, commit implementation. Phases are ordered so each builds only on
green predecessors.

- Phase 0 - Scaffold and harness. Makefile, directory layout, `ctest.h`, vendored
  schemas + `PINNED.txt`, pytest `validate.py` registry helper, `.gitignore`.
  RED: `sbom -h` prints usage and exits 0; the schema validator loads all three
  schemas and validates a hand-written minimal BOM. GREEN: minimal `main` printing
  usage; validator wired up.
- Phase 1 - Lexer. RED: continuation join with no inserted whitespace; trailing `\`
  at EOF; CRLF and LF; blank and `#`-comment logical lines ignored; a `\` mid-value
  (not at line end) preserved. GREEN: `lexer.c`.
- Phase 2 - Parser (no platform filtering yet). RED: section assignment; component
  header parse; keyword parse and value extraction; ID charset and uniqueness;
  missing `type`/`name` errors; invalid `type` value error; empty value equals
  undefined; qualifiers captured but not yet applied. GREEN: `parser.c`, `model.c`.
- Phase 3 - Platform resolution (`-D`). RED: `-D W` selects `[W]`/`[WO]`, skips
  `[O]`/`[]`; no `-D` includes all; `[]` skipped only when `-D` given; keyword
  variants (`version[W]` vs `version[O]`, `used-by[W]` vs `used-by[AO]`) resolve to
  one value; post-filter duplicate non-empty keyword handled per D1. GREEN:
  `platform.c`.
- Phase 4 - Dependencies, root, sort. RED: sort by `(section, sort-as|name)`; root =
  global first; `used-by` inversion to `dependsOn`; comma/space splitting; dangling
  target dropped with warning (D7); referential integrity holds. GREEN: `deps.c`.
- Phase 5 - CycloneDX mapping and JSON writer. RED: JSON escaping (embedded quotes,
  backslash, control chars, UTF-8 passthrough); type mapping; all three licence
  forms; `website`/`notices` external references; `metadata` with `-T`/`-U` fixed and
  with generated values; root in `metadata.component` and absent from `components[]`;
  byte-identical output on repeat runs. GREEN: `json.c`, `cyclonedx.c`, `uuid.c`.
- Phase 6 - CLI and I/O. RED: `-o` writes a file; stdout is the default; unknown flag
  and missing input errors; `-t sbom` accepted, `-t licences|hierarchy|csv` rejected
  with the out-of-scope message; `-U` accepts bare UUID or full `urn:uuid:` (D5).
  GREEN: finish `main.c`.
- Phase 7 - Full-sample integration and legitimacy. RED (then green by prior phases):
  generate for `dyalog-21.0.txt` with `-D W`, `-D O`, `-D A` and fixed `-T`/`-U`;
  schema-validate each; referential-integrity check; golden-file compare; assert the
  no-`-D` run behaves per D1. GREEN: fixtures, goldens, integration tests.
- Phase 8 - Hardening. RED: malformed inputs (missing colon, stray/empty qualifier,
  truncated continuation, oversized lines, invalid UTF-8, duplicate ID, dangling
  `used-by`) produce clear errors or defined behaviour, not crashes. GREEN: fixes;
  `make asan` and `make analyze` clean over the full sample.

## Testing strategy and legitimacy checks

Two layers. C unit tests (`ctest.h`) cover the pure functions where bugs are subtle:
logical-line assembly, qualifier matching and keyword resolution, `used-by`
inversion, sort ordering, and JSON escaping. Python `pytest` integration tests drive
the compiled binary as a black box and own the legitimacy checks.

Legitimacy of the generated CycloneDX (the headline requirement) is proven by:

- L1 Well-formedness: output parses as JSON (`json.load`) and is valid UTF-8.
- L2 Schema validation: validate against the pinned `bom-1.7.schema.json` with
  `spdx.schema.json` and `jsf-0.82.schema.json` registered by `$id`, using
  `jsonschema` Draft7Validator over a `referencing` Registry. This is the
  authoritative structural check and also validates every emitted SPDX `license.id`
  against the SPDX enum. Run on the full sample per platform and on crafted fixtures.
- L3 Required constants: `bomFormat == "CycloneDX"`, `specVersion == "1.7"`.
- L4 `serialNumber`: matches `^urn:uuid:[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$`
  both when generated and when supplied via `-U` (the `-U` value is lower-cased and
  pattern-checked per D5). A test asserts an uppercase or malformed `-U` exits non-zero
  rather than emitting an invalid `serialNumber`.
- L5 `timestamp`: ISO-8601/RFC-3339 when generated; equals the `-T` value when
  supplied.
- L6 Referential integrity (not enforced by the schema): every `dependencies.ref`
  and every `dependsOn` element resolves to `metadata.component.bom-ref` or a
  `components[].bom-ref`; no dangling and no duplicate refs.
- L7 Root correctness: `metadata.component` present with a `bom-ref` and not
  duplicated in `components[]`.
- L8 Licence `oneOf`: `licenses` never mixes `license` objects with `expression`.
- L9 Determinism: two runs with identical input and flags produce byte-identical
  output.
- L10 Platform correctness: `-D W` includes `dyaedit` and Windows-only components and
  the `version[W]`/`purl[W]` variants; `-D O` includes the `[O]`/`[AO]` variants and
  excludes Windows-only components; `[]` (`unixodbc`) appears only with no `-D`.
- L11 Optional second authority: if `cyclonedx-cli` is present, also run
  `cyclonedx validate --input-file <out> --input-version v1_7 --fail-on-errors`.
  Skipped (not failed) when the binary is unavailable.
- L12 Golden-file regression: committed goldens for the sample per platform, compared
  byte-for-byte; regenerated deliberately when output intentionally changes.

Determinism for L9/L12 relies on fixing `-T` and `-U` in tests and on the compiled-in
tool version (D8).

## Open decisions (defaulted; revisit if wrong)

- D1 No-`-D` duplicate keyword: when no `-D` is given, platform-divergent keywords
  such as `version[W]` and `version[O]` are both selected, which cannot be one field.
  Default: treat a post-filter duplicate non-empty keyword as an error naming the
  component and keyword, since real builds always pass `-D`. A combined all-platforms
  SBOM from the sample is therefore not produced (`cef` alone carries divergent
  `version`/`purl`/`cpe`); this is accepted. Alternative: first occurrence wins with a
  warning.
- D2 Continuation whitespace: each continuation physical line (lines 2..n of a logical
  line) is left-trimmed before joining, so the leading indentation is dropped and the
  author's trailing space before `\` acts as the word separator (the sample's
  consistent convention across its 52 continuation lines). The value is then everything
  after the first `:` with leading whitespace and the assembled value's trailing
  whitespace stripped; internal runs within a single physical line are preserved. This
  yields the intended `subject matter`, not `subject` followed by 14 spaces then
  `matter`, and so keeps every multi-line `description`/`copyright`/`licence-text`
  clean. Alternative: collapse all internal whitespace runs to one space (also fixes
  the sample, less faithful).
- D3 `notices` maps to `externalReferences` type `advisories` (a monitored source of
  security notices). Alternative: `release-notes` or `security-contact`.
- D4 `-t licences|hierarchy|csv` are out of scope and rejected with a clear message.
- D5 `-U` accepts a bare UUID or a full `urn:uuid:` value. The value is lower-cased and
  the resulting `urn:uuid:<uuid>` is validated against the schema `serialNumber`
  pattern `^urn:uuid:[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$`. A
  non-conforming value is rejected with a clear error and non-zero exit. `Usage.md`
  says the CLI does not enforce the format, but the SBOM schema (a `pattern`, always
  asserted) does, so enforcing at input keeps every emitted BOM L2/L4-valid.
- D6 A `dependencies` entry is emitted for every processed component; `dependsOn` is
  included only when non-empty.
- D7 A `used-by` target absent after platform filtering is dropped from the graph
  with a stderr warning, so the output stays valid.
- D8 Tool version: `metadata.tools.components[].version` is a fixed compiled-in
  constant (a `#define`), never derived from `git describe` or build time, so L9
  reruns and L12 goldens stay byte-stable across commits.

## Verification (end to end)

```
# one-time: create venv and install test deps; schemas are vendored under sbom/schema
python3 -m venv .venv && . .venv/bin/activate
pip install -r sbom/requirements-dev.txt

cd sbom
make                 # build the binary with strict warnings (-Werror)
make analyze         # gcc -fanalyzer, expect clean
make test            # C unit tests + pytest integration (includes L1-L10, L12)
make asan            # full suite under ASan/UBSan, expect clean

# manual smoke of the real sample, then independent validation
./sbom -D W -T 2026-07-09T00:00:00Z -U 00000000-0000-4000-8000-000000000000 \
       -o /tmp/dyalog-21.0.W.json ../supplied-files/dyalog-21.0.txt
python tests/integration/validate.py /tmp/dyalog-21.0.W.json   # schema + referential integrity
jq -e '.bomFormat=="CycloneDX" and .specVersion=="1.7"' /tmp/dyalog-21.0.W.json
```

Definition of done (per `CLAUDE.md`): full suite green, `make analyze` and `make
asan` clean, `docs/prs/<id>.md` accurate across cycles, and the latest review verdict
approved. This document is the canonical `docs/plans/` mirror of the plan reviewed in
`docs/reviews/sbom-generator.md`.
