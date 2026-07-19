This is a database migration utility written in C intended for Postgres on Linux.

Refer to the plan in PLAN.md. You may edit this plan.

If you need something that is unavailable, stop and ask for it.

If you need further information, ask for it.

If asked to discuss a concept, do not implement anything until told to proceed.

You may edit this file below this line as your own scratch space.

~~~~

The existing root-level C and Autotools files are exploratory and may be
removed. Do not preserve their structure or interfaces merely for
compatibility. Treat PLAN.md, the SQL behavior demonstrated by
flask-migratepg, and the C/Meson conventions demonstrated by libwrouter as the
current direction.

Implementation notes:

 * Prefer a greenfield Meson C11 layout with code divided by responsibility
   (CLI/options, connection handling, migration discovery, migration execution,
   and commands) and corresponding tests.
 * Let libpq resolve omitted connection parameters, including pgpass. Avoid
   duplicating libpq's credential-file parsing, precedence, matching, escaping,
   and permission checks.
 * Keep Python framework integrations thin: they should invoke or wrap the
   standalone migrapg CLI rather than reimplement migration discovery or
   execution.
 * Preserve deterministic bytewise filename ordering and operate only on
   regular, non-hidden files ending in `.sql`.
 * Consider storing a checksum with each applied filename so that modification
   of an already-applied migration can be detected. This is not yet a committed
   requirement in PLAN.md.
 * Prefer `text` over a fixed-width `char` column for migration filenames.
 * Integration tests should cover successful execution, rollback on SQL
   failure, repeat execution, modified migrations if checksums are adopted, and
   two concurrent runners.
 * The meaning of a Starlette integration remains to be specified because
   Starlette does not prescribe a single application CLI. A wrapper may need to
   target a concrete Click or Typer-based application convention.
