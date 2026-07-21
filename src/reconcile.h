#ifndef MIGRAPG_RECONCILE_H
#define MIGRAPG_RECONCILE_H

#include <stddef.h>

#include "execution_error.h"
#include "migrations.h"
#include "state.h"

struct migrapg_pending_migrations {
    size_t *indexes;
    size_t count;
    char **missing_filenames;
    size_t missing_count;
};

/** Compare sorted local and applied histories and identify pending and missing files. */
int migrapg_reconcile(
    const struct migrapg_migrations *local,
    const struct migrapg_applied_migrations *applied,
    struct migrapg_pending_migrations *pending,
    struct migrapg_execution_error *error
);

/** Release all pending indexes and copied missing filenames. */
void migrapg_pending_migrations_free(
    struct migrapg_pending_migrations *pending
);

#endif
