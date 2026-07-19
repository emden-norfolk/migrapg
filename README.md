# PostgreSQL Database Migrations

A tool for managing SQL migrations on PostgreSQL databases.

## Usage

```
migrapg -U username -d dbname -h localhost -W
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

To build and install:

```
autoreconf -i
./configure
make
sudo make install
```

## Ideas

https://github.com/pganalyze/libpg_query
