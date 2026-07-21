# Testing

The database integration tests will use a dedicated PostgreSQL role and
database. Create them with PostgreSQL's command-line utilities:

```sh
sudo -u postgres createuser --pwprompt migrapg_test
sudo -u postgres createdb --owner=migrapg_test migrapg_test
```

The test role does not need superuser or database-creation privileges. Owning
the dedicated database gives it permission to create and migrate objects in
that database.

To let libpq obtain the password without prompting, add an entry to
`~/.pgpass`:

```text
localhost:5432:migrapg_test:migrapg_test:password
```

Ensure that PostgreSQL will accept the password file:

```sh
chmod 600 ~/.pgpass
```

Define the connection information explicitly before running database tests:

```sh
export MIGRAPG_TEST_CONNINFO='host=localhost port=5432 dbname=migrapg_test user=migrapg_test'
```

Run the complete test suite with:

```sh
meson test -C build --print-errorlogs
```

The database connection test is skipped when `MIGRAPG_TEST_CONNINFO` is not
defined. The remaining unit tests do not require a running PostgreSQL server.
