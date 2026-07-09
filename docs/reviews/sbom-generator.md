# Review: Design plan - sbom (CycloneDX 1.7 generator)

Design review of the plan at `.claude/plans/i-want-a-c-structured-toucan.md`.
The plan declares its canonical mirror will be `docs/plans/sbom-generator.md`, so
this review uses the slug `sbom-generator`. No implementation exists yet; this is
a plan-stage review.

## Summary

A strong, unusually well-researched plan. Every factual claim I could check against
the live environment, the pinned CycloneDX 1.7 schema, and the real `dyalog-21.0.txt`
sample held up (see Verified claims below), including the 811-entry SPDX enum
membership of all 13 licence identifiers, the `metadata.tools` object form, and the
`$schema`-is-permitted-despite-`additionalProperties:false` subtlety. The architecture
(object files linked into both the binary and unit tests, C unit tests for pure logic
plus pytest black-box legitimacy checks, vendored schemas for offline validation) is
sound and matches the repository's TDD workflow.

Three items should be resolved before implementation. Two are open decisions the plan
already flagged (D2 and D5) that, taken at their stated defaults, produce output that is
either visibly poor or schema-invalid on the real sample; the third is a grammar-precision
gap where the plan's notation contradicts the sample it is built on. The remainder are
minor clarifications and notes. The design direction is approved; the changes below are
required before writing parser and CLI code.

## Findings

### Major: D2 continuation-whitespace default mangles the real sample

The sample contains 52 continuation lines across 30-plus components. The author's
consistent pattern is a single space before the trailing `\`, followed by an indented
continuation line, for example the flagship root component (`dyalog-21.0.txt:119-121`):

```
description: An APL-based development environment that allows both subject \
             matter experts and IT specialists to efficiently convert ideas \
             into software solutions.
```

`cat -A` confirms `subject \` carries a deliberate trailing space, and the continuation
line begins with 13 spaces of indentation. The trailing space is the author's word
separator: the intent is `subject matter`, achieved only if the continuation line's
leading indentation is dropped on join. The plan's D2 default (strip leading whitespace
after the `:` and trailing whitespace of the assembled value, but preserve internal runs
literally) instead yields `subject` followed by 14 spaces then `matter`. This corrupts
`metadata.component.description`, the first field a reader sees, and every other
multi-line `description`, `copyright`, and `licence-text` in the committed artefact.

Usage.md's "No whitespace is added between the joined lines" constrains the join from
inserting a separator; it does not make the continuation line's leading indentation
meaningful content. The author's trailing-space-before-`\` convention only makes sense
under leading-indentation stripping.

Recommendation: change the D2 default to left-trim each continuation physical line
(lines 2..n of a logical line) before joining. This preserves intentional internal
spacing within a physical line while removing the indentation artefact, and yields the
single spaces the author intended. The plan's stated alternative (collapse all internal
runs to one space) also fixes the sample but is less faithful.

Location: plan "Input format" point 1 and decision D2; evidence at
`supplied-files/dyalog-21.0.txt:119-121` and the 52 lines matching `\$`.

### Major: `-U` passthrough (D5) can emit schema-invalid output

The pinned `bom-1.7.schema.json` validates `serialNumber` with
`^urn:uuid:[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$`: lowercase
hex only, in canonical UUID shape. This is a `pattern` keyword, which validators always
assert (unlike `format`). D5 accepts any `-U` value "not validated for format" and emits
it verbatim with a `urn:uuid:` prefix. An uppercase UUID, or any non-conforming string,
therefore produces a BOM whose `serialNumber` fails the plan's own L2 schema check, which
directly contradicts the headline legitimacy guarantee.

The tests do not surface this because they fix `-U 00000000-0000-4000-8000-000000000000`
(lowercase, conforming). Usage.md says `-U` format is "not enforced" at the CLI, but the
SBOM schema enforces it in the output; the plan must reconcile the two.

Recommendation: lower-case-normalise `-U` and validate it against the serialNumber
pattern. Reject a non-conforming value with a clear error, or fall back to a generated
UUID with a stderr warning. State the chosen behaviour in D5.

Location: decision D5, legitimacy check L4; schema pattern verified in the pinned
`bom-1.7.schema.json`.

### Major: grammar notation contradicts the sample (token adjacency unstated)

The "Input format" section writes component and keyword lines as `> [QUAL] component-ID`
and `keyword [QUAL] : value`, with spaces around the qualifier and the colon. The real
sample has no such spaces: component headers are `>[W] dyaedit` and `>[] unixodbc` (no
space between `>` and `[`, a space after `]`), and keyword lines are `used-by[W]: value`
and `cpe: value` (qualifier glued to the keyword, no space before `:`). There are zero
keyword lines with a space before the colon in the sample.

The plan never states the adjacency rules, so an implementer following the notation
literally would build a whitespace-delimited tokeniser that fails on the real input.
Phase 7 would eventually catch this at GREEN, but the spec should be precise before
Phase 2.

Recommendation: state the exact rules: an optional `[QUAL]` immediately follows `>` or the
keyword with no intervening space; the keyword line's `:` has no preceding space; the
component-ID is separated from `>`/`]` by one or more spaces; the value is everything
after the first `:` with leading whitespace stripped (per D2).

Location: plan "Input format", structural-lines bullets; evidence at
`supplied-files/dyalog-21.0.txt` headers (`161`, `193`, `777`) and keyword lines
(`626`, `1109`).

### Minor: absent qualifier versus empty `[]` are conflated

The matching rule ("processed when the `-D` code is one of the letters, or no `-D` was
given") plus "QUAL is zero or more uppercase letters" merges two distinct cases: a line
with no brackets at all (always processed, any `-D`) and a line with empty `[]`
(processed only when no `-D`). The plan describes `[]` correctly in isolation but never
states the no-brackets case crisply. State all three: no qualifier is always processed;
`[]` is processed only with no `-D`; a non-empty `[LETTERS]` is processed when `-D`
matches a letter or no `-D` is given.

Location: plan "Platform qualifier" paragraph; decision surface for Phase 3.

### Minor: input-validation behaviour for licence constraints is unspecified

Usage.md constrains the input in two ways the plan enforces only on output: at most one
of `licence-text`/`licence-id`/`licence-expression` per component, and `licence-url`
valid only with `licence-text`. The plan's semantic rules cover the output `oneOf` but
do not define what happens when the input violates these (error naming the component,
or a precedence rule). The sample does not exercise either case, so the behaviour must be
decided rather than discovered. Recommend an explicit error, consistent with the D1
stance on ambiguous input.

Location: plan "Keywords" and "Semantic rules"; Phases 2 and 5.

### Minor: invalid-UTF-8 handling conflicts with the pass-through rule

The JSON-safety rule states bytes at or above 0x20 pass through as UTF-8, while Phase 8
lists "invalid UTF-8" among hardening inputs. Pass-through of an invalid byte sequence
would make the output fail L1 (valid UTF-8). Reconcile: state that input is validated as
UTF-8 (reject, or replace with U+FFFD) so the output is guaranteed valid UTF-8 regardless
of input.

Location: plan "Semantic rules" JSON safety; Phase 8; legitimacy check L1.

### Minor: the "HTTP 200" claim for the pinned URLs is stale

The three `http://cyclonedx.org/schema/...` URLs now return 301 and redirect to `https`,
returning 200 only after the redirect. This does not affect the design: the schemas are
vendored and the served files retain `$id` values under `http://cyclonedx.org/schema/`,
so an offline validator keyed on `$id` resolves exactly as the plan describes (verified).
Update the "return HTTP 200" bullet to note the redirect, or drop it since vendoring makes
live reachability irrelevant after the initial fetch.

Location: plan "Key facts verified" bullet 2.

### Note: D6 emits an entry per component, including bare leaf refs

Emitting a `dependencies` entry for every processed component produces many
`{"ref": "..."}` entries with no `dependsOn` for leaf libraries. This is schema-valid and
a deliberate completeness choice; noted only so the noise-versus-completeness trade-off is
a conscious one.

### Note: D1 forbids an all-platforms SBOM for the real sample

With no `-D`, the `cef` component alone carries divergent `version[W]`/`version[O]`,
`purl[W]`/`purl[O]`, and `cpe[W]`/`cpe[O]`, and many components carry
`used-by[W]`/`used-by[AO]`; under D1 the no-`-D` run errors. This is consistent with the
plan ("real builds always pass `-D`") and with Phase 7's assertion, but it means the tool
cannot produce a combined SBOM from `dyalog-21.0.txt`. Confirm that is acceptable.

### Note: `version: 21.0.__SVN__` is emitted verbatim

The root's version contains an SVN keyword placeholder. Emitting it verbatim is the
plan's stated decision and correct given SVN keyword expansion happens in the out-of-scope
product pipeline. A standalone run commits a literal `__SVN__`; confirm the downstream
pipeline performs the substitution.

### Note: pin the tool version for golden stability

`metadata.tools.components[].version` is `<tool-version>`. For L9/L12 determinism this must
be a fixed compiled-in constant, not derived from `git describe` at build time, or the
goldens drift between commits. State how the version is fixed in tests.

## Verified claims

Checked against the live environment, the pinned schema, and the sample; all correct:

- Toolchain: gcc 12.2, GNU Make 4.3, Python 3.11, jq 1.6, `gcc -fanalyzer` works; clang,
  cmake, cppcheck, clang-tidy, valgrind, and cyclonedx-cli all absent (so L11 is correctly
  optional and `make analyze` correctly relies on `-fanalyzer` as the only analyser).
- `bom-1.7.schema.json`: `$id` `http://cyclonedx.org/schema/bom-1.7.schema.json`, draft-07,
  top-level `required` `["bomFormat","specVersion"]`, `bomFormat` enum `["CycloneDX"]`,
  `version` type integer default 1, top-level `additionalProperties:false` with `$schema`
  a declared property (so the plan's `$schema` emission is valid).
- `component.type` enum includes application, library, data, file; `component.required`
  is `["type","name"]`; `externalReference.type` includes both `website` and `advisories`.
- `licenses` is an array of `oneOf[{license}|{expression}]`; `license` accepts `{id}` or
  `{name,url}` (so all three licence mappings are schema-valid, and L8's never-mix rule is
  stricter than the schema requires, which is fine).
- `metadata.tools` supports the modern `{components:[...]}` object form; `dependencies`
  items are `{ref (required), dependsOn, provides}`.
- SPDX: all 12 distinct `licence-id` values in the sample (Apache-2.0, BSD-2-Clause,
  BSD-3-Clause, BSL-1.0, CPOL-1.02, LGPL-2.1-or-later, LGPL-3.0-or-later, MIT, MS-PL,
  Unicode-3.0, Unlicense, Zlib) plus `PCRE2-exception` are present in the pinned
  `spdx.schema.json` enum (811 identifiers).
- Sample shape: 39 components, 5 sections (`% 0`..`% 4`), root `dyalog-development-environment`
  alone in section 0. The Dracula description carries embedded double quotes
  (`"The most famous theme ever created".`, line 969-980), confirming the JSON-escaping
  requirement. `purl`/`cpe`/`version`/`used-by` platform-variant keywords all exist.
  All `used-by` targets resolve to defined component IDs (no dangling refs before platform
  filtering), and the metadata root appears as a `used-by` target 18 times so it is
  connected to the dependency graph.
- The plan document itself conforms to CLAUDE.md: no em-dashes or en-dashes, no emojis,
  UK spelling.

## Verification

- Tests: not run. No implementation exists; this is a plan-stage design review. Under the
  TDD workflow, tests are written and shown to fail in Phase 0 onward.

## Recommendation

Approve with changes required before implementation. The architecture, tooling, phasing,
and legitimacy strategy are sound and the plan's factual groundwork is accurate. Resolve
the three Major items first: flip the D2 default to left-trim continuation lines (Phase 1),
validate and lower-case `-U` against the serialNumber pattern (Phases 5-6), and state the
grammar token-adjacency rules (Phase 2). Fold the Minor clarifications into the plan text
as the relevant phases are reached.

---

# Review round 2: revised plan

Re-review after the plan was revised (still no implementation; plan-stage review).

## Summary

The revision resolves every finding from round 1, each in the recommended direction and
with the supporting evidence folded into the plan text. The three Major items are closed:
D2 now left-trims continuation lines (lines 69-73, 344-353); `-U` is lower-cased and
pattern-checked against the schema `serialNumber` regex with a non-zero exit on a
non-conforming value (D5 lines 357-362, L4 lines 309-312); and the grammar section now
states exact token adjacency with sample-matching examples (lines 77-90). The five Minor
and actionable Note items are also closed: the three-case qualifier rule (92-97), input-side
licence-constraint enforcement (174-177), UTF-8 validation on read (178-179), the corrected
HTTP-redirect note (26-29), the accepted no-`-D` consequence (340-343), verbatim `__SVN__`
with expansion attributed to the product build (139), and a new D8 pinning the tool version
for golden stability (367-369). The plan is now in strong shape. Three new Minor items
remain, all implementation-detail refinements that surface during the relevant phases and
none of which affects the architecture.

## Findings

### Resolved from round 1

All round-1 findings are addressed: Major D2 (continuation whitespace), Major D5 (`-U`
schema validity), Major grammar adjacency, and Minors on qualifier cases, licence input
constraints, invalid-UTF-8 handling, and the stale HTTP claim. No residual concern on any
of them.

### Minor: `-std=c11 -Werror` breaks `getline`/`getrandom` without a feature-test macro

The plan commits to `-std=c11 ... -Werror` (build section) and to `getline(3)` and
`getrandom(2)` (architecture section) but does not define a feature-test macro. Verified in
this environment (gcc 12.2): `gcc -std=c11 -Wall -Wextra -Werror` on a `getline` call fails
to compile (`ssize_t` undeclared, `getline` implicitly declared) because `-std=c11` defines
`__STRICT_ANSI__` and hides POSIX declarations. Results across macros:

```
(none)                        getline=FAIL  getrandom=OK
_POSIX_C_SOURCE=200809L        getline=OK    getrandom=OK
_DEFAULT_SOURCE                getline=OK    getrandom=OK
_GNU_SOURCE                    getline=OK    getrandom=OK
```

`getrandom` happens to survive under bare `-std=c11` on this glibc, but that is
version-dependent and should not be relied on. Recommendation: define `-D_DEFAULT_SOURCE`
in the Makefile `CFLAGS` (the minimal choice that exposes both the POSIX `getline` and the
BSD-extension `getrandom`), or a per-file `#define` before the first include. This would
otherwise halt Phase 0/1 GREEN immediately.

Location: plan build section (CFLAGS) and architecture section (`getline`/`getrandom`);
Phase 0.

### Minor: de-duplicate `dependsOn` entries (schema requires uniqueItems)

The pinned schema declares `dependency.dependsOn` with `uniqueItems: true`. The plan's L6
guarantees no duplicate `dependencies.ref` but does not state that each `dependsOn` array is
de-duplicated. A malformed `used-by` list with a repeated id (for example `used-by: X, X`),
or overlapping resolved variants, would emit a duplicate `dependsOn` element and fail L2 on
that fixture. The real sample has no duplicate ids within any `used-by` list, so the
headline output is unaffected, but Phase 8 hardening should de-duplicate `dependsOn` (and
ideally the `used-by` parse). Recommendation: state that `dependsOn` arrays are
de-duplicated, consistent with the existing no-duplicate-refs guarantee.

Location: plan "Semantic rules" / L6; Phase 4 and Phase 8.

### Minor: Phase 1 RED tests should pin the D2 left-trim behaviour explicitly

The D2 left-trim is now the plan's most consequential lexer behaviour, but Phase 1's RED
list reads "continuation join with no inserted whitespace", which pins the no-insert rule,
not the leading-indentation strip. Add an explicit Phase 1 unit test asserting that an
indented continuation line is left-trimmed and that the trailing-space-before-`\` convention
yields a single-space join (the root `description` is a ready fixture: it must assemble to
`... both subject matter experts ...`, not with a run of spaces). Without it, the headline
D2 fix has no direct unit-level guard and is only covered indirectly by the Phase 7 golden.

Location: plan Phase 1 RED list; decision D2.

### Note: state when licence input constraints are checked

The licence input-constraint enforcement (at most one of
`licence-text`/`licence-id`/`licence-expression`; `licence-url` only with `licence-text`)
must run after platform resolution, since these keywords can in principle carry qualifiers.
The sample has no licence-* qualifiers (verified: zero), so it is not exercised, but stating
"checked post-platform-resolution" removes ambiguity for the implementer.

## Verification

- Tests: not run. No implementation exists; plan-stage review. Build-flag and library claims
  were verified empirically against the target toolchain (gcc 12.2), and the schema
  constraints (`dependsOn` uniqueItems, `serialNumber` pattern) against the pinned
  `bom-1.7.schema.json`.

## Recommendation

Approve. The design, architecture, phasing, and legitimacy strategy are sound and every
round-1 finding is resolved. The three remaining Minor items are implementation details:
add `-D_DEFAULT_SOURCE` to CFLAGS (Phase 0), de-duplicate `dependsOn` (Phases 4 and 8), and
add an explicit Phase 1 test for the D2 left-trim. None blocks starting implementation;
handle them inline in the phases noted.
