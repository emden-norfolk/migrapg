# Testing

The complete suite contains focused C tests, database-independent Python
black-box tests of the built CLI, and opt-in PostgreSQL tests. The Python tests
use only the standard library; PostgreSQL scenarios invoke the installed
`psql` client.

## Test database

Database tests must target a dedicated disposable database. They drop and
recreate the `migrapg` schema and test fixture tables, so never point them at a
database containing data that must be retained.

Create a role and database with PostgreSQL's command-line utilities:

```sh
sudo -u postgres createuser --pwprompt migrapg_test
sudo -u postgres createdb --owner=migrapg_test migrapg_test
```

The role does not need superuser or database-creation privileges. Ownership of
the dedicated database gives it the permissions required by the tests.

Add its password to libpq's
[password file](https://www.postgresql.org/docs/current/libpq-pgpass.html):

```text
localhost:5432:migrapg_test:migrapg_test:password
```

PostgreSQL requires restrictive permissions on this file:

```sh
chmod 600 ~/.pgpass
```

Define the target explicitly:

```sh
export MIGRAPG_TEST_CONNINFO='host=localhost port=5432 dbname=migrapg_test user=migrapg_test'
```

## Running tests

Build and run every test with:

```sh
meson compile -C build
meson test -C build --print-errorlogs
```

When `MIGRAPG_TEST_CONNINFO` is absent, PostgreSQL-dependent tests return
Meson's skip status. Focused non-database tests and the Python CLI/filesystem
scenarios still run.

The database tests are intentionally non-parallel because they share the
internal advisory-lock key and disposable schema. The Python runner also starts
two real `migrapg` processes to verify concurrent execution.
