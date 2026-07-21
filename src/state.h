#ifndef MIGRAPG_STATE_H
#define MIGRAPG_STATE_H

#include <libpq-fe.h>

#include "execution_error.h"

/* Create migrapg's database-owned schema and migration history table. */
int migrapg_state_initialize(
    PGconn *connection,
    struct migrapg_execution_error *error
);

#endif
