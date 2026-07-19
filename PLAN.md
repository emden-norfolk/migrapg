Plan:

 * Refer to the flask-migratepg plugin. Follow the SQL file conventions
   therein. Develop a CLI tool that will achieve the same, but as a standalone
   framework-agnostic utility.
 * Use libpq's standard connection resolution. Explicit CLI connection options
   take precedence; omitted values fall back to the usual libpq environment,
   service, default, and pgpass handling. Do not implement a separate .pgpass
   parser unless behavior beyond libpq is required.
 * Follow the C coding conventions and Meson build structure under libwrouter.
 * Add Python plugins for Starlette, Flask, and other similar frameworks that
   provide a CLI with them, and thereby wrap the CLI migration tool with the
   CLI of the framework.
 * Debian package and eventual release to APT repositories.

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

 * Execute each migration and insert its tracking record in the same database
   transaction. A failure must roll back both the migration and its record.
 * Acquire a PostgreSQL advisory lock for the migration run so that concurrent
   migrapg processes cannot race to apply the same files. Release it when the
   session ends, including after an error.
 * Define and document how migration files containing transaction-control
   statements, or PostgreSQL statements that cannot execute in a transaction,
   are handled.

The two submodules in this repository are provided as a reference and will be
removed in the future.
