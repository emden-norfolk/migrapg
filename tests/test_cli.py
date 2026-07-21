#!/usr/bin/env python3

from pathlib import Path
import re
import subprocess
import sys
import tempfile


def run(command, expected=0):
    """Run a command, capture its output, and require the expected status."""
    result = subprocess.run(command, text=True, capture_output=True, check=False)
    if result.returncode != expected:
        raise AssertionError(
            f"command returned {result.returncode}, expected {expected}: {command!r}\n"
            f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
        )
    return result


def test_new(binary):
    """Verify CLI creation, daily sequencing, output, and name validation."""
    with tempfile.TemporaryDirectory(prefix="migrapg-new-") as directory:
        first = run([str(binary), "new", directory, "add_users"])
        second = run([str(binary), "new", directory, "add_users"])
        first_path = Path(first.stdout.strip())
        second_path = Path(second.stdout.strip())

        assert first_path.parent == Path(directory)
        assert second_path.parent == Path(directory)
        assert re.fullmatch(r"\d{8}_001_add_users\.sql", first_path.name)
        assert re.fullmatch(r"\d{8}_002_add_users\.sql", second_path.name)
        assert first_path.read_bytes() == b""
        assert second_path.read_bytes() == b""

        invalid = run([str(binary), "new", directory, "bad/name"], expected=1)
        assert "letters, digits" in invalid.stderr


def main():
    """Run database-independent black-box CLI scenarios supplied by Meson."""
    if len(sys.argv) != 2:
        raise AssertionError("expected MIGRAPG argument")
    test_new(Path(sys.argv[1]).resolve())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
