#define _POSIX_C_SOURCE 200809L

#include "reconcile.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/** Release the complete reconciliation result and reset it to empty. */
void
migrapg_pending_migrations_free(struct migrapg_pending_migrations *pending)
{
    size_t index;

    for (index = 0; index < pending->missing_count; ++index)
        free(pending->missing_filenames[index]);
    free(pending->missing_filenames);
    free(pending->indexes);
    *pending = (struct migrapg_pending_migrations) {0};
}

/** Copy an unverifiable historical filename into the reconciliation result. */
static int
append_missing(
    struct migrapg_pending_migrations *pending,
    const char *filename,
    struct migrapg_execution_error *error
)
{
    char *copy = strdup(filename);

    if (copy == NULL) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_VERIFY,
            filename,
            errno,
            "cannot allocate missing migration warning: %s",
            strerror(errno)
        );
        return -1;
    }
    pending->missing_filenames[pending->missing_count++] = copy;
    return 0;
}

/** Compare both sorted histories without treating missing historical files as fatal. */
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
    if (local->count > 0)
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
    if (applied->count > SIZE_MAX / sizeof *pending->missing_filenames) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_VERIFY,
            NULL,
            0,
            "too many applied migrations"
        );
        goto fail;
    }
    if (applied->count > 0) {
        pending->missing_filenames =
            calloc(applied->count, sizeof *pending->missing_filenames);
    }
    if (applied->count > 0 && pending->missing_filenames == NULL) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_VERIFY,
            NULL,
            errno,
            "cannot allocate missing migration list: %s",
            strerror(errno)
        );
        goto fail;
    }

    /* Both inputs are bytewise sorted, so one pass identifies pending files. */
    for (local_index = 0; local_index < local->count; ++local_index) {
        const struct migrapg_migration *migration = &local->items[local_index];

        while (applied_index < applied->count
            && strcmp(applied->items[applied_index].filename, migration->filename) < 0) {
            if (append_missing(
                    pending,
                    applied->items[applied_index].filename,
                    error
                ) != 0)
                goto fail;
            ++applied_index;
        }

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
    while (applied_index < applied->count) {
        if (append_missing(
                pending,
                applied->items[applied_index].filename,
                error
            ) != 0)
            goto fail;
        ++applied_index;
    }
    return 0;

fail:
    migrapg_pending_migrations_free(pending);
    return -1;
}
