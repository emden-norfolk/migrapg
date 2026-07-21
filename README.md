# PostgreSQL Database Migrations

A tool for managing SQL migrations on PostgreSQL databases.

## Usage

```sh
migrapg -U username -d dbname -h localhost -W execute
migrapg new database/migrations add_users
```

`new` creates an empty `YYYYMMDD_NNN_name.sql` file. Names may contain letters,
digits, underscores, and hyphens.

## Connecting to PostgreSQL

Connection options will follow the conventions used by PostgreSQL command-line
tools. Explicit command-line values take precedence, while omitted values are
left for libpq to resolve from its standard environment variables, service
configuration, and built-in defaults.

When no password is supplied, libpq will fall back to the user's PostgreSQL
password file (`~/.pgpass`, or the file selected by `PGPASSFILE`). migrapg will
rely on libpq for this lookup rather than parsing the password file itself, so
it prompts only if the server then reports that a password is required. Use
`-W` to prompt before connecting or `-w` to prohibit prompting. The usual
libpq matching, escaping, and file-permission rules apply.

## Migration SQL limitations

migrapg will manage the transaction surrounding each migration. Migration
files must therefore not contain transaction-control statements such as
`BEGIN`, `START TRANSACTION`, `COMMIT`, or `ROLLBACK`, because they would
interfere with the transaction used to apply the migration and record it as
complete.

Migration files are sent directly to PostgreSQL rather than interpreted by
`psql`. Consequently, `psql` metacommands such as `\i`, `\set`, and `\copy`
are not supported.

## Exit statuses

The CLI uses stable statuses so it can be wrapped by framework integrations:

- `0`: the command completed successfully.
- `1`: execution failed, including filesystem, connection, checksum, or SQL
  failures.
- `2`: command-line usage was invalid.

An applied migration that is no longer present locally produces a warning but
does not fail execution, because its recorded checksum cannot be compared with
missing file contents.

## Compiling

The current executable parses and validates these options but the commands are
placeholders; it does not connect to PostgreSQL or create or execute migrations
yet.

Prerequisites:

```sh
sudo apt install libssl-dev libpq-dev pkg-config
```

To build and test:

```sh
meson setup build
meson compile -C build
meson test -C build
```

## Ideas

https://github.com/pganalyze/libpg_query
