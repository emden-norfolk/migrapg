#include "executor.h"

#include <stdlib.h>

/* Command helpers consume their PGresult and retain any failure details. */
static int
execute_command(
    PGconn *connection,
    const char *sql,
    enum migrapg_execution_stage stage,
    const char *filename,
    struct migrapg_execution_error *error
)
{
    PGresult *result = PQexec(connection, sql);

    if (result == NULL) {
        migrapg_execution_error_set_connection(error, stage, filename, connection);
        return -1;
    }
    if (PQresultStatus(result) != PGRES_COMMAND_OK) {
        migrapg_execution_error_set_result(error, stage, filename, result);
        PQclear(result);
        return -1;
    }
    PQclear(result);
    return 0;
}

static int
execute_sql(
    PGconn *connection,
    const struct migrapg_migration *migration,
    struct migrapg_execution_error *error
)
{
    PGresult *result = PQexec(connection, migration->sql);
    ExecStatusType status;

    if (result == NULL) {
        migrapg_execution_error_set_connection(
            error,
            MIGRAPG_STAGE_EXECUTE,
            migration->filename,
            connection
        );
        return -1;
    }
    status = PQresultStatus(result);
    if (status != PGRES_COMMAND_OK
        && status != PGRES_TUPLES_OK
        && status != PGRES_EMPTY_QUERY) {
        migrapg_execution_error_set_result(
            error,
            MIGRAPG_STAGE_EXECUTE,
            migration->filename,
            result
        );
        PQclear(result);
        return -1;
    }
    PQclear(result);
    return 0;
}

static int
record_migration(
    PGconn *connection,
    const struct migrapg_migration *migration,
    struct migrapg_execution_error *error
)
{
    const char *values[] = {
        migration->filename,
        (const char *)migration->checksum,
    };
    const int lengths[] = {0, MIGRAPG_CHECKSUM_SIZE};
    const int formats[] = {0, 1};
    PGresult *result = PQexecParams(
        connection,
        "INSERT INTO migrapg.migrations (filename, checksum) VALUES ($1, $2)",
        2,
        NULL,
        values,
        lengths,
        formats,
        0
    );

    if (result == NULL) {
        migrapg_execution_error_set_connection(
            error,
            MIGRAPG_STAGE_RECORD,
            migration->filename,
            connection
        );
        return -1;
    }
    if (PQresultStatus(result) != PGRES_COMMAND_OK) {
        migrapg_execution_error_set_result(
            error,
            MIGRAPG_STAGE_RECORD,
            migration->filename,
            result
        );
        PQclear(result);
        return -1;
    }
    PQclear(result);
    return 0;
}

static void
rollback_after_error(
    PGconn *connection,
    struct migrapg_execution_error *error
)
{
    struct migrapg_execution_error rollback_error;

    /* Keep the triggering error primary while retaining rollback failure context. */
    if (execute_command(
            connection,
            "ROLLBACK",
            MIGRAPG_STAGE_ROLLBACK,
            error->filename,
            &rollback_error
        ) != 0)
        migrapg_execution_error_set_rollback(error, &rollback_error);
}

int
migrapg_migration_execute(
    PGconn *connection,
    const struct migrapg_migration *migration,
    struct migrapg_execution_error *error
)
{
    /* Migration effects and their history record form one atomic transaction. */
    if (execute_command(
            connection,
            "BEGIN",
            MIGRAPG_STAGE_BEGIN,
            migration->filename,
            error
        ) != 0)
        return -1;

    if (execute_sql(connection, migration, error) != 0) {
        rollback_after_error(connection, error);
        return -1;
    }
    if (record_migration(connection, migration, error) != 0) {
        rollback_after_error(connection, error);
        return -1;
    }
    if (execute_command(
            connection,
            "COMMIT",
            MIGRAPG_STAGE_COMMIT,
            migration->filename,
            error
        ) != 0) {
        rollback_after_error(connection, error);
        return -1;
    }
    return 0;
}
