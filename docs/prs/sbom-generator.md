# PR: sbom - a C generator for CycloneDX 1.7 SBOM files

Design: `docs/plans/sbom-generator.md`. Review: `docs/reviews/sbom-generator.md`.

## Summary

A new dependency-free C program, `sbom`, reads one plain-text component database
(format per `supplied-files/Usage.md`) and emits a CycloneDX 1.7 JSON BOM. It
consumes only the text file. The tool lives under `sbom/` and is the first C code
in the repository, so it also establishes the C build and test layout.

The generated output is proven legitimate by validating it against the official
CycloneDX 1.7 JSON schema (vendored and pinned), plus referential-integrity and
semantic checks the schema itself does not enforce.

## What changed

New tool under `sbom/`:

- `src/`: `main.c` (CLI, I/O), `lexer.c` (logical-line assembly, UTF-8 check),
  `parser.c` (sections, components, platform-qualified keywords), `platform.c`
  (`-D` qualifier resolution), `model.c` (component model, allocation helpers),
  `deps.c` (used-by inversion, sort, root, dependency graph), `json.c` (JSON DOM
  and pretty-printer with escaping), `cyclonedx.c` (model to CycloneDX 1.7),
  `uuid.c` (v4 generation and `-U` validation).
- `schema/`: `bom-1.7.schema.json`, `spdx.schema.json`, `jsf-0.82.schema.json`,
  pinned by commit SHA in `PINNED.txt`.
- `tests/`: C unit tests (`ctest.h` harness) for the pure logic and
  `tests/integration/` pytest black-box tests owning the legitimacy checks.
- `Makefile`, `requirements-dev.txt`, `README.md`.

Repository: `.gitignore` gains C build artefacts; `sbom/tests/.gitignore` ignores
built unit-test executables.

Input to CycloneDX mapping, platform-qualifier semantics, dependency inversion,
sorting, licence handling and JSON escaping are as specified in the plan.

## Testing

C unit tests (110 checks, 0 failures) cover logical-line assembly and continuation
left-trim, comment and blank handling, UTF-8 validation, platform matching, the
parser (required fields, invalid type, duplicate id and keyword, licence
constraints, empty-value-is-undefined, platform filtering, empty qualifier),
dependency inversion and sorting with dangling-edge dropping, and JSON escaping.

pytest integration (32 tests) drives the built binary and validates output against
the pinned schema, checks referential integrity, exercises the CLI, platform
variants and golden files.

Run:

```
python3 -m venv .venv && .venv/bin/pip install -r sbom/requirements-dev.txt
cd sbom && make test      # C unit tests + pytest, all green
make ubsan                # full suite under UBSan, clean
make analyze              # advisory
```

## Legitimacy evidence

- Schema validation: the full sample (`dyalog-21.0.txt`) built with `-D W`, `-D O`
  and `-D A` validates against the pinned CycloneDX 1.7 schema with 0 errors; all
  four fixtures validate. SPDX `license.id` values are validated through the
  vendored `spdx.schema.json`.
- Referential integrity: 0 dangling or duplicate refs; every emitted component has
  a `dependencies` entry.
- Constants: `bomFormat` "CycloneDX", `specVersion` "1.7", `version` 1.
- serialNumber matches the RFC-4122 urn pattern (generated and via `-U`).
- Determinism: repeated runs with fixed `-T`/`-U` are byte-identical; three golden
  files are committed.
- Platform correctness: `-D W` includes Windows-only components (e.g. `dyaedit`)
  and the `[W]` keyword variants; `-D O` excludes them; the empty-qualifier
  component (`unixodbc`) appears only with no `-D`; `cef` version differs by
  platform; no `-D` on the sample errors per D1.

Component counts: the sample has 60 component headers. `-D W` emits 59 components
(only the empty-qualifier `unixodbc` is skipped), `-D O` 48, `-D A` 39.

## Deviations and notes

- L4 / D5 reconciliation: a `-U` value is lower-cased then validated. An uppercase
  but otherwise valid UUID is therefore normalised and accepted (emitted
  lowercase), not rejected; only a malformed value is rejected with a non-zero
  exit. This keeps every emitted serialNumber schema-valid and is consistent with
  D5. The plan's L4 wording ("uppercase rejected") is superseded by this.
- Sanitizers: UBSan (`make ubsan`) runs cleanly across the whole suite and is the
  reliable local memory gate here. ASan/LSan cannot run in this sandbox: the WSL2
  kernel's ASLR entropy breaks ASan shadow mapping (repeated "DEADLYSIGNAL") and
  `setarch -R` / `sysctl` are privileged-denied. Where LSan did execute (all three
  full-sample builds and several unit tests) it reported no leaks. `make asan` is
  retained as a CI gate for ASan-compatible hosts.
- `make analyze` (gcc -fanalyzer) is advisory. Its only finding is a known
  false-positive malloc-leak report in `strlist_push`, where the allocation is
  stored into the caller's array.
- One real leak was found by review and fixed before this point: on a parse error
  mid-component the in-progress component is now freed via a single cleanup path.

## Definition of done

- Full suite green (C unit tests + pytest). Yes.
- UBSan clean; ASan deferred to CI (environment limitation documented). 
- Strict `-Werror` build with `-Wconversion -Wshadow -Wcast-qual` and more. Yes.
- This document and the plan describe what changed and why. Yes.
- Latest review verdict: approve-with-changes; the three Major items were folded
  into the plan before implementation.
