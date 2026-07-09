import json
import subprocess
import sys
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import validate as V  # noqa: E402

SBOM_ROOT = HERE.parents[1]                 # the sbom/ directory
BIN = SBOM_ROOT / "sbom"
SAMPLE = SBOM_ROOT.parent / "supplied-files" / "dyalog-21.0.txt"
FIXTURES = HERE / "fixtures"

FIXED_TS = "2026-07-09T00:00:00Z"
FIXED_UUID = "00000000-0000-4000-8000-000000000000"


@pytest.fixture(scope="session")
def validator():
    return V.build_validator()


@pytest.fixture
def run_sbom():
    """Run the binary; return the CompletedProcess."""
    def _run(args, input_path=None):
        cmd = [str(BIN)] + [str(a) for a in args]
        if input_path is not None:
            cmd.append(str(input_path))
        return subprocess.run(cmd, capture_output=True, text=True)
    return _run


@pytest.fixture
def gen_bom(run_sbom):
    """Run with fixed timestamp/UUID plus extra args; assert success; return the
    parsed BOM."""
    def _gen(input_path, extra_args=()):
        args = ["-T", FIXED_TS, "-U", FIXED_UUID, *extra_args]
        cp = run_sbom(args, input_path)
        assert cp.returncode == 0, cp.stderr
        return json.loads(cp.stdout)
    return _gen
