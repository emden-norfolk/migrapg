#include "connection.h"
#include "executor.h"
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

/** Execute a test query and return its result after checking the expected status. */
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

/** Assert that a scalar count query returns the expected decimal value. */
static void
check_count(PGconn *connection, const char *query, const char *expected)
{
    PGresult *result = execute(connection, query, PGRES_TUPLES_OK);

    CHECK(PQntuples(result) == 1);
    CHECK(PQnfields(result) == 1);
    CHECK(strcmp(PQgetvalue(result, 0, 0), expected) == 0);
    PQclear(result);
}

/** Exercise migration transaction boundaries against the configured database. */
int
main(void)
{
    const char *connection_string = getenv("MIGRAPG_TEST_CONNINFO");
    const struct migrapg_connection_options options = {
        .connection_string = connection_string,
    };
    struct migrapg_execution_error error;
    char connection_error[MIGRAPG_CONNECTION_ERROR_SIZE];
    PGconn *connection;
    struct migrapg_migration success = {
        .filename = "001_success.sql",
        .sql = "CREATE TABLE migrapg_executor_test (value integer);"
            "INSERT INTO migrapg_executor_test VALUES (42);",
        .checksum = {0x11},
    };
    struct migrapg_migration failure = {
        .filename = "002_failure.sql",
        .sql = "CREATE TABLE migrapg_executor_rollback_test (value integer);"
            "SELECT 1 / 0;",
        .checksum = {0x22},
    };
    struct migrapg_migration record_failure = {
        .filename = "001_success.sql",
        .sql = "CREATE TABLE migrapg_executor_record_rollback_test "
            "(value integer);",
        .checksum = {0x33},
    };
    struct migrapg_migration boundary = {
        .sql = "",
        .checksum = {0x44},
    };
    char accepted_filename[256];
    char rejected_filename[257];

    if (connection_string == NULL || connection_string[0] == '\0') {
        fprintf(stderr, "MIGRAPG_TEST_CONNINFO is not defined; skipping\n");
        return 77;
    }
    connection = migrapg_connection_open(&options, connection_error);
    if (connection == NULL) {
        fprintf(stderr, "connection failed: %s\n", connection_error);
        return EXIT_FAILURE;
    }

    CHECK(migrapg_lock_acquire(connection, &error) == 0);
    PQclear(execute(connection, "DROP SCHEMA IF EXISTS migrapg CASCADE", PGRES_COMMAND_OK));
    PQclear(execute(connection, "DROP TABLE IF EXISTS migrapg_executor_test", PGRES_COMMAND_OK));
    PQclear(execute(connection, "DROP TABLE IF EXISTS migrapg_executor_rollback_test", PGRES_COMMAND_OK));
    PQclear(execute(connection, "DROP TABLE IF EXISTS migrapg_executor_record_rollback_test", PGRES_COMMAND_OK));
    CHECK(migrapg_state_initialize(connection, &error) == 0);

    CHECK(migrapg_migration_execute(connection, &success, &error) == 0);
    check_count(connection, "SELECT count(*) FROM migrapg_executor_test", "1");
    check_count(connection, "SELECT count(*) FROM migrapg.migrations", "1");
    check_count(
        connection,
        "SELECT count(*) FROM migrapg.migrations "
        "WHERE filename = '001_success.sql' "
        "AND checksum = decode('11' || repeat('00', 31), 'hex')",
        "1"
    );

    CHECK(migrapg_migration_execute(connection, &failure, &error) == -1);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_POSTGRESQL);
    CHECK(error.stage == MIGRAPG_STAGE_EXECUTE);
    CHECK(strcmp(error.filename, "002_failure.sql") == 0);
    CHECK(strcmp(error.sqlstate, "22012") == 0);
    CHECK(!error.rollback_failed);
    check_count(
        connection,
        "SELECT count(*) FROM pg_catalog.pg_class "
        "WHERE oid = to_regclass('migrapg_executor_rollback_test')",
        "0"
    );
    check_count(connection, "SELECT count(*) FROM migrapg.migrations", "1");

    CHECK(migrapg_migration_execute(connection, &record_failure, &error) == -1);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_POSTGRESQL);
    CHECK(error.stage == MIGRAPG_STAGE_RECORD);
    CHECK(strcmp(error.filename, "001_success.sql") == 0);
    CHECK(strcmp(error.sqlstate, "23505") == 0);
    CHECK(!error.rollback_failed);
    check_count(
        connection,
        "SELECT count(*) FROM pg_catalog.pg_class "
        "WHERE oid = to_regclass('migrapg_executor_record_rollback_test')",
        "0"
    );
    check_count(connection, "SELECT count(*) FROM migrapg.migrations", "1");

    /* Linux permits 255-byte names; the table rejects anything larger. */
    memset(accepted_filename, 'a', 251);
    memcpy(accepted_filename + 251, ".sql", 5);
    boundary.filename = accepted_filename;
    CHECK(migrapg_migration_execute(connection, &boundary, &error) == 0);
    check_count(connection, "SELECT count(*) FROM migrapg.migrations", "2");

    memset(rejected_filename, 'b', 252);
    memcpy(rejected_filename + 252, ".sql", 5);
    boundary.filename = rejected_filename;
    CHECK(migrapg_migration_execute(connection, &boundary, &error) == -1);
    CHECK(error.stage == MIGRAPG_STAGE_RECORD);
    CHECK(strcmp(error.sqlstate, "23514") == 0);
    check_count(connection, "SELECT count(*) FROM migrapg.migrations", "2");

    PQclear(execute(connection, "DROP TABLE migrapg_executor_test", PGRES_COMMAND_OK));
    PQclear(execute(connection, "DROP SCHEMA migrapg CASCADE", PGRES_COMMAND_OK));
    CHECK(migrapg_lock_release(connection, &error) == 0);
    PQfinish(connection);
    return EXIT_SUCCESS;
}
