#include "reconcile.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void
migrapg_pending_migrations_free(struct migrapg_pending_migrations *pending)
{
    free(pending->indexes);
    *pending = (struct migrapg_pending_migrations) {0};
}

int
migrapg_reconcile(
    const struct migrapg_migrations *local,
    const struct migrapg_applied_migrations *applied,
    struct migrapg_pending_migrations *pending,
    struct migrapg_execution_error *error
)
{
    size_t local_index;
    size_t applied_index = 0;

    *pending = (struct migrapg_pending_migrations) {0};
    if (local->count == 0)
        return 0;
    if (local->count > SIZE_MAX / sizeof *pending->indexes) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_VERIFY,
            NULL,
            0,
            "too many local migrations"
        );
        return -1;
    }
    pending->indexes = malloc(local->count * sizeof *pending->indexes);
    if (local->count > 0 && pending->indexes == NULL) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_VERIFY,
            NULL,
            errno,
            "cannot allocate pending migration list: %s",
            strerror(errno)
        );
        return -1;
    }

    /* Both inputs are bytewise sorted, so one pass identifies pending files. */
    for (local_index = 0; local_index < local->count; ++local_index) {
        const struct migrapg_migration *migration = &local->items[local_index];

        while (applied_index < applied->count
            && strcmp(
                applied->items[applied_index].filename,
                migration->filename
            ) < 0)
            ++applied_index;

        if (applied_index == applied->count
            || strcmp(
                applied->items[applied_index].filename,
                migration->filename
            ) != 0) {
            pending->indexes[pending->count++] = local_index;
            continue;
        }
        if (memcmp(
                applied->items[applied_index].checksum,
                migration->checksum,
                MIGRAPG_CHECKSUM_SIZE
            ) != 0) {
            migrapg_execution_error_set_checksum(
                error,
                migration->filename,
                applied->items[applied_index].checksum,
                migration->checksum
            );
            migrapg_pending_migrations_free(pending);
            return -1;
        }
        ++applied_index;
    }
    return 0;
}
