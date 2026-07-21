#ifndef MIGRAPG_STATE_H
#define MIGRAPG_STATE_H

#include <stddef.h>
#include <libpq-fe.h>

#include "execution_error.h"
#include "migrations.h"

struct migrapg_applied_migration {
    char *filename;
    unsigned char checksum[MIGRAPG_CHECKSUM_SIZE];
};

struct migrapg_applied_migrations {
    struct migrapg_applied_migration *items;
    size_t count;
};

/* Create migrapg's database-owned schema and migration history table. */
int migrapg_state_initialize(
    PGconn *connection,
    struct migrapg_execution_error *error
);

int migrapg_state_load(
    PGconn *connection,
    struct migrapg_applied_migrations *migrations,
    struct migrapg_execution_error *error
);

void migrapg_applied_migrations_free(
    struct migrapg_applied_migrations *migrations
);

#endif
