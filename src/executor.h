#ifndef MIGRAPG_EXECUTOR_H
#define MIGRAPG_EXECUTOR_H

#include <libpq-fe.h>

#include "execution_error.h"
#include "migrations.h"

/* Execute and record one migration atomically in its own transaction. */
int migrapg_migration_execute(
    PGconn *connection,
    const struct migrapg_migration *migration,
    struct migrapg_execution_error *error
);

#endif
