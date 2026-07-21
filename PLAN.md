Plan:

 * Refer to the flask-migratepg plugin for useful behavior and SQL file
   conventions. Develop a standalone, framework-agnostic utility; compatibility
   with the reference implementation is not a constraint.
 * Use libpq's standard connection resolution. Explicit CLI connection options
   take precedence; omitted values fall back to the usual libpq environment,
   service, default, and pgpass handling. Do not implement a separate .pgpass
   parser unless behavior beyond libpq is required.
 * Follow the C coding conventions and Meson build structure under libwrouter.
 * Add Python plugins for Starlette, Flask, and other similar frameworks that
   provide a CLI with them, and thereby wrap the CLI migration tool with the
   CLI of the framework.
 * Debian package and eventual release to APT repositories. Packaging is
   deferred until the binary has been exercised in real projects.

CLI:

 * Provide `migrapg execute [PATH]` to execute pending migrations, with PATH
   defaulting to `database/migrations`.
 * Provide `migrapg new [PATH] NAME` to create a migration using the
   `YYYYMMDD_NNN_name.sql` convention.
 * Support PostgreSQL-style connection options (`-h`, `-p`, `-U`, `-d`, `-W`,
   and `-w`) and a connection string. Connection parameters not supplied on the
   command line are resolved by libpq.
 * Give commands useful, documented exit statuses so framework plugins can wrap
   the executable without duplicating migration logic.

Execution:

 * Treat the migrations tracking table as internal migrapg state. Embed its
   `CREATE TABLE IF NOT EXISTS` SQL in the compiled C program and initialise it
   as part of execution. Do not expose creation of this table as a migration.
 * Store internal state in the dedicated `migrapg` schema, using the fully
   qualified table name `migrapg.migrations`. Create this schema and table in
   each targeted database. One migration history per database is sufficient;
   multiple independent migration histories within the same database are out
   of scope.
 * Store each applied migration's filename, raw 32-byte SHA-256 checksum, and
   application timestamp. Reject a previously applied migration when its
   current checksum differs from the recorded checksum.
 * Execute each migration and insert its tracking record in the same database
   transaction. A failure must roll back both the migration and its record.
 * Acquire a PostgreSQL advisory lock for the migration run so that concurrent
   migrapg processes cannot race to apply the same files. Release it when the
   session ends, including after an error.
 * Define and document how migration files containing transaction-control
   statements, or PostgreSQL statements that cannot execute in a transaction,
   are handled.

Execution sequence:

 1. Discover, read, sort, and checksum local migration files.
 2. Connect to PostgreSQL using libpq connection resolution.
 3. Acquire the session-level advisory lock.
 4. Initialise the internal tracking table if it does not exist.
 5. Load recorded migration filenames and checksums.
 6. Reject modified migrations by comparing recorded and current checksums.
 7. Execute each pending migration and insert its tracking record in one
    transaction, rolling back and stopping on the first failure.
 8. Release the advisory lock and close the connection on success or failure.

Implemented architecture:

 * Database state, locking, checksum comparison, transaction, orchestration,
   and CLI usability are implemented.
 * Keep presentation concerns out of the execution functions. Preserve enough
   structured context, including the execution stage, migration filename, and
   PostgreSQL diagnostic, for later user-friendly error messages.
 * Put a concise docblock on the orchestration function documenting the
   connection and execution sequence, resource ownership, and stop-on-error
   behavior.
 * Integration tests cover first-run table initialisation, successful and
   repeated execution, checksum mismatch, rollback on SQL failure, and two
   concurrent runners.
 * Production modules retain separate C headers and source files but build as
   one private static library. Black-box executable scenarios use Python;
   focused algorithm and low-level tests remain in C.

The two submodules in this repository are provided as a reference and will be
removed in the future.
