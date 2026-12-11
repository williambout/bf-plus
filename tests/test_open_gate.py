"""Host-only tests for the open-gate planner; no firmware or camera needed."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


SOURCE = Path(__file__).resolve().parents[1] / "research" / "open_gate"
COMPILER = shutil.which("cc") or shutil.which("clang")


@unittest.skipUnless(COMPILER, "requires a host C compiler")
class OpenGatePlannerTests(unittest.TestCase):
    def test_planner(self):
        with tempfile.TemporaryDirectory(prefix="bf-open-gate-") as directory:
            binary = Path(directory) / "test_bf_open_gate"
            subprocess.run(
                [COMPILER, "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
                 str(SOURCE / "bf_open_gate.c"), str(SOURCE / "test_bf_open_gate.c"),
                 "-o", str(binary)],
                check=True,
            )
            subprocess.run([str(binary)], check=True)
