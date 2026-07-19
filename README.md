# PostgreSQL Database Migrations

A tool for managing SQL migrations on PostgreSQL databases.

## Usage

```sh
migrapg -U username -d dbname -h localhost -W execute
```

## Connecting to PostgreSQL

Connection options will follow the conventions used by PostgreSQL command-line
tools. Explicit command-line values take precedence, while omitted values are
left for libpq to resolve from its standard environment variables, service
configuration, and built-in defaults.

When no password is supplied, libpq will fall back to the user's PostgreSQL
password file (`~/.pgpass`, or the file selected by `PGPASSFILE`). migrapg will
rely on libpq for this lookup rather than parsing the password file itself, so
the usual libpq matching, escaping, and file-permission rules apply.

## Compiling

The current executable parses and validates these options but the commands are
placeholders; it does not connect to PostgreSQL or create or execute migrations
yet.

To build and test:

```sh
meson setup build
meson compile -C build
meson test -C build
```

## Ideas

https://github.com/pganalyze/libpg_query
