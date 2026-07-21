#include "state.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Kept in the executable because this is internal state, not a migration. */
static const char initialize_sql[] =
    "CREATE SCHEMA IF NOT EXISTS migrapg;"
    "CREATE TABLE IF NOT EXISTS migrapg.migrations ("
    "filename text PRIMARY KEY CHECK (octet_length(filename) <= 255),"
    "checksum bytea NOT NULL CHECK (octet_length(checksum) = 32),"
    "applied_at timestamptz NOT NULL DEFAULT current_timestamp"
    ");";

int
migrapg_state_initialize(
    PGconn *connection,
    struct migrapg_execution_error *error
)
{
    PGresult *result = PQexec(connection, initialize_sql);

    if (result == NULL) {
        migrapg_execution_error_set_connection(
            error,
            MIGRAPG_STAGE_INITIALIZE,
            NULL,
            connection
        );
        return -1;
    }
    if (PQresultStatus(result) != PGRES_COMMAND_OK) {
        migrapg_execution_error_set_result(
            error,
            MIGRAPG_STAGE_INITIALIZE,
            NULL,
            result
        );
        PQclear(result);
        return -1;
    }
    PQclear(result);
    return 0;
}

void
migrapg_applied_migrations_free(
    struct migrapg_applied_migrations *migrations
)
{
    size_t index;

    for (index = 0; index < migrations->count; ++index)
        free(migrations->items[index].filename);
    free(migrations->items);
    *migrations = (struct migrapg_applied_migrations) {0};
}

int
migrapg_state_load(
    PGconn *connection,
    struct migrapg_applied_migrations *migrations,
    struct migrapg_execution_error *error
)
{
    PGresult *result;
    int row_count;
    int row;

    *migrations = (struct migrapg_applied_migrations) {0};
    /* Binary results expose bytea checksums directly as their stored 32 bytes. */
    result = PQexecParams(
        connection,
        "SELECT filename, checksum FROM migrapg.migrations "
        "ORDER BY filename COLLATE \"C\"",
        0,
        NULL,
        NULL,
        NULL,
        NULL,
        1
    );
    if (result == NULL) {
        migrapg_execution_error_set_connection(
            error,
            MIGRAPG_STAGE_LOAD,
            NULL,
            connection
        );
        return -1;
    }
    if (PQresultStatus(result) != PGRES_TUPLES_OK) {
        migrapg_execution_error_set_result(
            error,
            MIGRAPG_STAGE_LOAD,
            NULL,
            result
        );
        PQclear(result);
        return -1;
    }
    if (PQnfields(result) != 2) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_LOAD,
            NULL,
            0,
            "PostgreSQL returned an unexpected migration-history result"
        );
        PQclear(result);
        return -1;
    }

    row_count = PQntuples(result);
    if ((size_t)row_count > SIZE_MAX / sizeof *migrations->items) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_LOAD,
            NULL,
            0,
            "too many applied migration records"
        );
        PQclear(result);
        return -1;
    }
    migrations->items = calloc((size_t)row_count, sizeof *migrations->items);
    if (row_count > 0 && migrations->items == NULL) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_LOAD,
            NULL,
            errno,
            "cannot allocate applied migration list: %s",
            strerror(errno)
        );
        PQclear(result);
        return -1;
    }

    for (row = 0; row < row_count; ++row) {
        const int filename_size = PQgetlength(result, row, 0);
        const int checksum_size = PQgetlength(result, row, 1);
        char *filename;

        if (PQgetisnull(result, row, 0)
            || PQgetisnull(result, row, 1)
            || checksum_size != MIGRAPG_CHECKSUM_SIZE) {
            migrapg_execution_error_set_local(
                error,
                MIGRAPG_STAGE_LOAD,
                NULL,
                0,
                "PostgreSQL returned an invalid migration-history record"
            );
            goto fail;
        }
        filename = malloc((size_t)filename_size + 1);
        if (filename == NULL) {
            migrapg_execution_error_set_local(
                error,
                MIGRAPG_STAGE_LOAD,
                NULL,
                errno,
                "cannot allocate applied migration filename: %s",
                strerror(errno)
            );
            goto fail;
        }
        memcpy(filename, PQgetvalue(result, row, 0), (size_t)filename_size);
        filename[filename_size] = '\0';
        migrations->items[row].filename = filename;
        memcpy(
            migrations->items[row].checksum,
            PQgetvalue(result, row, 1),
            MIGRAPG_CHECKSUM_SIZE
        );
        ++migrations->count;
    }

    PQclear(result);
    return 0;

fail:
    PQclear(result);
    migrapg_applied_migrations_free(migrations);
    return -1;
}
