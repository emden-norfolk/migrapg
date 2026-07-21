#include "lock.h"

#include <stdlib.h>
#include <string.h>

/* The decimal key encodes the ASCII bytes "migrapg" in a 64-bit integer. */
#define MIGRAPG_LOCK_KEY "30796665482997863"

static PGresult *
execute_lock_query(
    PGconn *connection,
    const char *query,
    enum migrapg_execution_stage stage,
    struct migrapg_execution_error *error
)
{
    PGresult *result = PQexec(connection, query);

    if (result == NULL) {
        migrapg_execution_error_set_connection(error, stage, NULL, connection);
        return NULL;
    }
    if (PQresultStatus(result) != PGRES_TUPLES_OK) {
        migrapg_execution_error_set_result(error, stage, NULL, result);
        PQclear(result);
        return NULL;
    }
    if (PQntuples(result) != 1 || PQnfields(result) != 1) {
        migrapg_execution_error_set_local(
            error,
            stage,
            NULL,
            0,
            "PostgreSQL returned an unexpected advisory-lock result"
        );
        PQclear(result);
        return NULL;
    }
    return result;
}

int
migrapg_lock_acquire(
    PGconn *connection,
    struct migrapg_execution_error *error
)
{
    PGresult *result = execute_lock_query(
        connection,
        "SELECT pg_advisory_lock(" MIGRAPG_LOCK_KEY ")",
        MIGRAPG_STAGE_LOCK,
        error
    );

    if (result == NULL)
        return -1;
    PQclear(result);
    return 0;
}

int
migrapg_lock_try_acquire(
    PGconn *connection,
    int *acquired,
    struct migrapg_execution_error *error
)
{
    PGresult *result = execute_lock_query(
        connection,
        "SELECT pg_try_advisory_lock(" MIGRAPG_LOCK_KEY ")",
        MIGRAPG_STAGE_LOCK,
        error
    );

    if (result == NULL)
        return -1;
    if (strcmp(PQgetvalue(result, 0, 0), "t") == 0) {
        *acquired = 1;
    } else if (strcmp(PQgetvalue(result, 0, 0), "f") == 0) {
        *acquired = 0;
    } else {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_LOCK,
            NULL,
            0,
            "PostgreSQL returned an invalid pg_try_advisory_lock value"
        );
        PQclear(result);
        return -1;
    }
    PQclear(result);
    return 0;
}

int
migrapg_lock_release(
    PGconn *connection,
    struct migrapg_execution_error *error
)
{
    PGresult *result = execute_lock_query(
        connection,
        "SELECT pg_advisory_unlock(" MIGRAPG_LOCK_KEY ")",
        MIGRAPG_STAGE_UNLOCK,
        error
    );
    int released;

    if (result == NULL)
        return -1;
    released = strcmp(PQgetvalue(result, 0, 0), "t") == 0;
    PQclear(result);
    if (!released) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_UNLOCK,
            NULL,
            0,
            "the migrapg advisory lock was not held by this session"
        );
        return -1;
    }
    return 0;
}
