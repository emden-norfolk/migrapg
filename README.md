# migrapg

`migrapg` is a small PostgreSQL migration utility for Linux. It discovers SQL
files, verifies previously applied migrations by checksum, and applies each
pending migration in its own transaction.

## Usage

Execute migrations from the default `database/migrations` directory:

```sh
migrapg -h localhost -U username -d dbname execute
```

Use another directory or a libpq connection string:

```sh
migrapg -c 'host=localhost dbname=example user=example' execute migrations
```

Create an empty migration in the default or an explicit directory:

```sh
migrapg new add_users
migrapg new migrations add_users
```

The resulting name has the form `YYYYMMDD_NNN_name.sql`. Names may contain
letters, digits, underscores, and hyphens. The directory must already exist.

Run `migrapg --help` for the complete option list.

## Migration behavior

Migration discovery:

- considers only regular, non-hidden files ending in `.sql`;
- orders filenames bytewise for deterministic execution;
- reads and computes a SHA-256 checksum of every file before connecting;
- treats an unrecorded file as pending;
- rejects an applied file whose contents no longer match its recorded checksum;
- warns when an applied filename is no longer present locally, because its
  checksum cannot be verified.

`migrapg` creates its internal `migrapg.migrations` table in the target
database. It records each filename, raw SHA-256 checksum, and application time.
One target database has one migration history.

Each pending file and its history record are committed in the same
[PostgreSQL transaction](https://www.postgresql.org/docs/current/tutorial-transactions.html).
Execution stops on the first failure and rolls back that migration. A
session-level [`pg_advisory_lock`](https://www.postgresql.org/docs/current/functions-admin.html#FUNCTIONS-ADVISORY-LOCKS)
serializes concurrent runners targeting the same database.

## Connecting to PostgreSQL

Connection options follow PostgreSQL command-line conventions. Explicit
command-line values take precedence; omitted values are resolved by
[libpq](https://www.postgresql.org/docs/current/libpq-connect.html) from its
standard environment, service configuration, and built-in defaults. Supported
options include `-h`, `-p`, `-U`, `-d`, and `-c` for a
[connection string](https://www.postgresql.org/docs/current/libpq-connect.html#LIBPQ-CONNSTRING).

When no password is supplied, libpq can use the standard
[password file](https://www.postgresql.org/docs/current/libpq-pgpass.html):
`~/.pgpass`, or the file selected by `PGPASSFILE`. `migrapg` does not parse that
file itself, so libpq's matching, escaping, and permission rules apply.

By default, `migrapg` prompts only if the server reports that a password is
required after libpq's normal resolution. Use `-W` to prompt before connecting
or `-w` to prohibit prompting. PostgreSQL also documents the available
[libpq environment variables](https://www.postgresql.org/docs/current/libpq-envars.html).

## Migration SQL limitations

The complete contents of each file are sent directly to PostgreSQL as one
query buffer; `migrapg` does not parse or split SQL statements.

`migrapg` manages the surrounding transaction. Migration files must not contain
transaction-control statements such as `BEGIN`, `START TRANSACTION`, `COMMIT`,
or `ROLLBACK`, because they interfere with the transaction used to apply and
record the migration.

Files are not interpreted by `psql`. Its metacommands, including `\i`, `\set`,
and `\copy`, are therefore unsupported. `COPY FROM STDIN` and a
nontransactional migration mode are also unsupported.

## Exit statuses

- `0`: the command completed successfully.
- `1`: execution failed, including filesystem, connection, checksum, or SQL
  failures.
- `2`: command-line usage was invalid.

## Building

The project requires a C11 compiler, Meson, Ninja, pkg-config, libpq, and
libcrypto. On Ubuntu, install the development prerequisites with:

```sh
sudo apt install build-essential meson ninja-build pkg-config libpq-dev libssl-dev
```

Build and run the non-database tests with:

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
```

See [TESTS.md](TESTS.md) to configure and run the PostgreSQL integration tests.
The executable is produced at `build/migrapg`. This build uses Meson's default
`/usr/local` prefix, so the following installs `/usr/local/bin/migrapg`:

```sh
sudo meson install -C build
```

Choose another prefix when configuring a new build directory, for example
`meson setup --prefix="$HOME/.local" build-user`. See Meson's
[installation documentation](https://mesonbuild.com/Running-Meson.html#installing)
for prefix and staging options.
