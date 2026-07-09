# sbom

A dependency-free C program that reads one plain-text component database and
emits a CycloneDX 1.7 SBOM in JSON. The input format is described in
`../supplied-files/Usage.md`; the design is recorded in
`../docs/plans/sbom-generator.md`.

## Build

```
make            # build ./sbom with strict warnings (-Werror)
```

Requires gcc and GNU Make. No third-party C libraries.

## Usage

```
sbom [-D PLATFORM-CODE] [-o OUTPUT.json] [-T TIMESTAMP] [-U UUID] [-t sbom] [-h] INPUTFILE.txt
```

- `-D CODE` process only definitions for platform CODE (one uppercase letter);
  without `-D`, every definition is processed. Real per-platform SBOMs pass `-D`.
- `-o FILE` write to FILE instead of stdout.
- `-T TIME` metadata timestamp (default: current UTC time).
- `-U UUID` serialNumber UUID (default: randomly generated). The value is
  lower-cased and validated against the CycloneDX serialNumber pattern.
- `-t TYPE` output type; only `sbom` is supported (the default).

Example:

```
./sbom -D W -o dyalog-21.0.W.json ../supplied-files/dyalog-21.0.txt
```

## Test

```
python3 -m venv ../.venv && ../.venv/bin/pip install -r requirements-dev.txt
make test       # C unit tests + pytest integration (schema + referential checks)
make ubsan      # full suite under UndefinedBehaviorSanitizer (reliable gate)
make analyze    # gcc -fanalyzer, advisory
make asan       # ASan/UBSan; CI gate, needs ASan-compatible ASLR entropy
```

The CycloneDX schemas are vendored under `schema/` (pinned by commit SHA in
`schema/PINNED.txt`), so validation runs offline.
