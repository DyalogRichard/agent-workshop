"""Validate a CycloneDX 1.7 JSON BOM against the vendored schema and check
dependency referential integrity (which the schema itself does not enforce).

Usable as a library (build_validator, schema_errors, referential_errors) and as
a CLI: `python validate.py FILE.json`.
"""

import json
import sys
from pathlib import Path

from referencing import Registry, Resource
from referencing.jsonschema import DRAFT7
from jsonschema import Draft7Validator

SCHEMA_DIR = Path(__file__).resolve().parents[2] / "schema"


def build_validator(schema_dir=SCHEMA_DIR):
    def load(name):
        return json.loads((schema_dir / name).read_text())

    schemas = [load(n) for n in
               ("bom-1.7.schema.json", "spdx.schema.json", "jsf-0.82.schema.json")]
    registry = Registry().with_resources(
        [(s["$id"], Resource.from_contents(s, default_specification=DRAFT7))
         for s in schemas])
    return Draft7Validator(schemas[0], registry=registry)


def schema_errors(doc, validator=None):
    v = validator or build_validator()
    return [e.message for e in v.iter_errors(doc)]


def referential_errors(doc):
    """Every dependency ref and dependsOn entry must resolve to a bom-ref
    declared on metadata.component or a components[] entry, with no duplicates."""
    defined = set()
    primary = doc.get("metadata", {}).get("component")
    if primary and primary.get("bom-ref"):
        defined.add(primary["bom-ref"])
    for c in doc.get("components", []):
        if c.get("bom-ref"):
            defined.add(c["bom-ref"])

    errors = []
    seen = set()
    for dep in doc.get("dependencies", []):
        ref = dep.get("ref")
        if ref in seen:
            errors.append(f"duplicate dependency ref '{ref}'")
        seen.add(ref)
        if ref not in defined:
            errors.append(f"dangling ref '{ref}'")
        for target in dep.get("dependsOn", []):
            if target not in defined:
                errors.append(f"dangling dependsOn '{target}'")
    return errors


def main(argv):
    if len(argv) != 2:
        print("usage: validate.py FILE.json", file=sys.stderr)
        return 2
    doc = json.loads(Path(argv[1]).read_text())
    se = schema_errors(doc)
    re_ = referential_errors(doc)
    for e in se:
        print("schema:", e)
    for e in re_:
        print("ref:", e)
    if se or re_:
        print(f"INVALID ({len(se)} schema, {len(re_)} referential)")
        return 1
    print("valid")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
