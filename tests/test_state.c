#include "connection.h"
#include "lock.h"
#include "state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expression)                                                     \
    do {                                                                      \
        if (!(expression)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n",                    \
                __FILE__, __LINE__, #expression);                             \
            exit(EXIT_FAILURE);                                               \
        }                                                                     \
    } while (0)

static PGresult *
execute(PGconn *connection, const char *query, ExecStatusType expected)
{
    PGresult *result = PQexec(connection, query);

    if (result == NULL || PQresultStatus(result) != expected) {
        fprintf(stderr, "test query failed: %s", PQerrorMessage(connection));
        PQclear(result);
        exit(EXIT_FAILURE);
    }
    return result;
}

int
main(void)
{
    const char *connection_string = getenv("MIGRAPG_TEST_CONNINFO");
    struct migrapg_connection_options options;
    struct migrapg_execution_error error;
    char connection_error[MIGRAPG_CONNECTION_ERROR_SIZE];
    PGconn *connection;
    PGresult *result;
    struct migrapg_applied_migrations migrations;
    size_t index;

    if (connection_string == NULL || connection_string[0] == '\0') {
        fprintf(stderr, "MIGRAPG_TEST_CONNINFO is not defined; skipping\n");
        return 77;
    }

    options = (struct migrapg_connection_options) {
        .connection_string = connection_string,
    };
    connection = migrapg_connection_open(&options, connection_error);
    if (connection == NULL) {
        fprintf(stderr, "connection failed: %s\n", connection_error);
        return EXIT_FAILURE;
    }

    CHECK(migrapg_lock_acquire(connection, &error) == 0);
    PQclear(execute(connection, "BEGIN", PGRES_COMMAND_OK));
    PQclear(execute(connection, "DROP SCHEMA IF EXISTS migrapg CASCADE", PGRES_COMMAND_OK));

    CHECK(migrapg_state_initialize(connection, &error) == 0);
    CHECK(migrapg_state_initialize(connection, &error) == 0);

    result = execute(
        connection,
        "SELECT a.attname, pg_catalog.format_type(a.atttypid, a.atttypmod), "
        "a.attnotnull "
        "FROM pg_catalog.pg_attribute AS a "
        "WHERE a.attrelid = 'migrapg.migrations'::regclass "
        "AND a.attnum > 0 AND NOT a.attisdropped "
        "ORDER BY a.attnum",
        PGRES_TUPLES_OK
    );
    CHECK(PQntuples(result) == 3);
    CHECK(strcmp(PQgetvalue(result, 0, 0), "filename") == 0);
    CHECK(strcmp(PQgetvalue(result, 0, 1), "text") == 0);
    CHECK(strcmp(PQgetvalue(result, 0, 2), "t") == 0);
    CHECK(strcmp(PQgetvalue(result, 1, 0), "checksum") == 0);
    CHECK(strcmp(PQgetvalue(result, 1, 1), "bytea") == 0);
    CHECK(strcmp(PQgetvalue(result, 1, 2), "t") == 0);
    CHECK(strcmp(PQgetvalue(result, 2, 0), "applied_at") == 0);
    CHECK(strcmp(PQgetvalue(result, 2, 1), "timestamp with time zone") == 0);
    CHECK(strcmp(PQgetvalue(result, 2, 2), "t") == 0);
    PQclear(result);

    PQclear(execute(
        connection,
        "INSERT INTO migrapg.migrations (filename, checksum) VALUES "
        "('z_last.sql', decode(repeat('22', 32), 'hex')), "
        "('A_first.sql', decode(repeat('11', 32), 'hex'))",
        PGRES_COMMAND_OK
    ));
    CHECK(migrapg_state_load(connection, &migrations, &error) == 0);
    CHECK(migrations.count == 2);
    CHECK(strcmp(migrations.items[0].filename, "A_first.sql") == 0);
    CHECK(strcmp(migrations.items[1].filename, "z_last.sql") == 0);
    for (index = 0; index < MIGRAPG_CHECKSUM_SIZE; ++index) {
        CHECK(migrations.items[0].checksum[index] == 0x11);
        CHECK(migrations.items[1].checksum[index] == 0x22);
    }
    migrapg_applied_migrations_free(&migrations);
    CHECK(migrations.items == NULL);
    CHECK(migrations.count == 0);

    PQclear(execute(connection, "ROLLBACK", PGRES_COMMAND_OK));

    /* A database error must retain its PostgreSQL diagnostics and load stage. */
    PQclear(execute(connection, "BEGIN", PGRES_COMMAND_OK));
    PQclear(execute(connection, "DROP SCHEMA IF EXISTS migrapg CASCADE", PGRES_COMMAND_OK));
    CHECK(migrapg_state_load(connection, &migrations, &error) == -1);
    CHECK(migrations.items == NULL);
    CHECK(migrations.count == 0);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_POSTGRESQL);
    CHECK(error.stage == MIGRAPG_STAGE_LOAD);
    CHECK(strcmp(error.sqlstate, "42P01") == 0);
    CHECK(error.message[0] != '\0');
    PQclear(execute(connection, "ROLLBACK", PGRES_COMMAND_OK));

    CHECK(migrapg_lock_release(connection, &error) == 0);
    PQfinish(connection);
    return EXIT_SUCCESS;
}
