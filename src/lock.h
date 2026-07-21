#ifndef MIGRAPG_LOCK_H
#define MIGRAPG_LOCK_H

#include <libpq-fe.h>

#include "execution_error.h"

/* pg_advisory_lock serializes complete migration runs within one database. */
int migrapg_lock_acquire(
    PGconn *connection,
    struct migrapg_execution_error *error
);

int migrapg_lock_try_acquire(
    PGconn *connection,
    int *acquired,
    struct migrapg_execution_error *error
);

int migrapg_lock_release(
    PGconn *connection,
    struct migrapg_execution_error *error
);

#endif
