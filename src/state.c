#include "state.h"

#include <stdlib.h>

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
