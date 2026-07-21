#!/usr/bin/env python3

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


LOCK_KEY = 30796665482997863


def run(command, expected=0):
    """Run a command, capture its output, and require the expected status."""
    result = subprocess.run(command, text=True, capture_output=True, check=False)
    if result.returncode != expected:
        raise AssertionError(
            f"command returned {result.returncode}, expected {expected}: {command!r}\n"
            f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
        )
    return result


def psql(conninfo, sql):
    """Execute SQL through the installed PostgreSQL CLI and return plain output."""
    result = run([
        "psql",
        "-X",
        "-v",
        "ON_ERROR_STOP=1",
        "-Atq",
        conninfo,
        "-c",
        sql,
    ])
    return result.stdout.strip()


def reset_database(conninfo):
    """Reset shared test objects while holding migrapg's advisory lock."""
    psql(
        conninfo,
        f"SELECT pg_advisory_lock({LOCK_KEY});"
        "DROP SCHEMA IF EXISTS migrapg CASCADE;"
        "DROP TABLE IF EXISTS migrapg_runner_test;"
        "DROP TABLE IF EXISTS migrapg_runner_rollback_test;"
        "DROP TABLE IF EXISTS migrapg_runner_concurrency_test;"
        f"SELECT pg_advisory_unlock({LOCK_KEY});",
    )


def execute(binary, conninfo, migrations, expected=0):
    """Run the built CLI against one migration directory."""
    return run([
        str(binary),
        "-c",
        conninfo,
        "execute",
        str(migrations),
    ], expected)


def assert_count(conninfo, relation, expected):
    """Require a relation to contain the expected number of rows."""
    actual = psql(conninfo, f"SELECT count(*) FROM {relation}")
    if actual != str(expected):
        raise AssertionError(f"{relation} has {actual} rows, expected {expected}")


def test_success_repeat_and_checksum(binary, conninfo, fixtures):
    """Verify success, repeat execution, warnings, and checksum rejection."""
    success = fixtures / "success"
    reset_database(conninfo)
    execute(binary, conninfo, success)
    assert_count(conninfo, "migrapg.migrations", 2)
    assert_count(conninfo, "migrapg_runner_test", 1)

    execute(binary, conninfo, success)
    assert_count(conninfo, "migrapg.migrations", 2)
    assert_count(conninfo, "migrapg_runner_test", 1)

    with tempfile.TemporaryDirectory(prefix="migrapg-missing-") as directory:
        result = execute(binary, conninfo, directory)
        assert "001_create_table.sql" in result.stderr
        assert "002_insert_row.sql" in result.stderr

    with tempfile.TemporaryDirectory(prefix="migrapg-changed-") as directory:
        changed = Path(directory)
        shutil.copytree(success, changed, dirs_exist_ok=True)
        with (changed / "002_insert_row.sql").open("a", encoding="utf-8") as stream:
            stream.write("\n-- changed\n")
        result = execute(binary, conninfo, changed, expected=1)
        assert "002_insert_row.sql" in result.stderr
        assert "recorded:" in result.stderr
        assert "current:" in result.stderr
    assert_count(conninfo, "migrapg.migrations", 2)
    assert_count(conninfo, "migrapg_runner_test", 1)


def test_sql_failure(binary, conninfo, fixtures):
    """Verify that failing SQL rolls back effects and its history record."""
    reset_database(conninfo)
    result = execute(binary, conninfo, fixtures / "failure", expected=1)
    assert "001_rollback.sql" in result.stderr
    assert "SQLSTATE 22012" in result.stderr
    assert_count(conninfo, "migrapg.migrations", 0)
    missing = psql(
        conninfo,
        "SELECT count(*) FROM pg_catalog.pg_class "
        "WHERE oid = to_regclass('migrapg_runner_rollback_test')",
    )
    assert missing == "0"


def test_empty_inputs(binary, conninfo, fixtures):
    """Verify that no migrations and an empty migration are valid inputs."""
    reset_database(conninfo)
    with tempfile.TemporaryDirectory(prefix="migrapg-empty-") as directory:
        execute(binary, conninfo, directory)
    assert_count(conninfo, "migrapg.migrations", 0)

    execute(binary, conninfo, fixtures / "empty")
    assert_count(conninfo, "migrapg.migrations", 1)


def test_incompatible_state(binary, conninfo, fixtures):
    """Verify that incompatible internal state produces a useful load error."""
    reset_database(conninfo)
    psql(
        conninfo,
        "CREATE SCHEMA migrapg;"
        "CREATE TABLE migrapg.migrations (unexpected integer)",
    )
    result = execute(binary, conninfo, fixtures / "success", expected=1)
    assert "load" in result.stderr
    assert "SQLSTATE 42703" in result.stderr
    reset_database(conninfo)


def test_concurrent_processes(binary, conninfo, fixtures):
    """Verify that two real CLI processes apply a migration only once."""
    reset_database(conninfo)
    psql(
        conninfo,
        "CREATE TABLE migrapg_runner_concurrency_test "
        "(value integer PRIMARY KEY)",
    )
    command = [
        str(binary),
        "-c",
        conninfo,
        "execute",
        str(fixtures / "concurrency"),
    ]
    processes = [
        subprocess.Popen(command, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        for _ in range(2)
    ]
    for process in processes:
        stdout, stderr = process.communicate()
        if process.returncode != 0:
            raise AssertionError(
                f"concurrent migrapg returned {process.returncode}\n"
                f"stdout:\n{stdout}\nstderr:\n{stderr}"
            )
    assert_count(conninfo, "migrapg.migrations", 1)
    assert_count(conninfo, "migrapg_runner_concurrency_test", 1)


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
    """Run black-box CLI scenarios using paths supplied by Meson."""
    conninfo = os.environ.get("MIGRAPG_TEST_CONNINFO")
    if not conninfo:
        print("MIGRAPG_TEST_CONNINFO is not defined; skipping", file=sys.stderr)
        return 77
    if len(sys.argv) != 3:
        raise AssertionError("expected MIGRAPG and FIXTURE_DIR arguments")

    binary = Path(sys.argv[1]).resolve()
    fixtures = Path(sys.argv[2])
    try:
        test_new(binary)
        test_success_repeat_and_checksum(binary, conninfo, fixtures)
        test_sql_failure(binary, conninfo, fixtures)
        test_empty_inputs(binary, conninfo, fixtures)
        test_incompatible_state(binary, conninfo, fixtures)
        test_concurrent_processes(binary, conninfo, fixtures)
    finally:
        reset_database(conninfo)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
