#include "runner.h"

#include "executor.h"
#include "lock.h"
#include "migrations.h"
#include "reconcile.h"
#include "state.h"

#include <stdlib.h>

/** Release warning data retained after an execution and reset the report. */
void
migrapg_execution_report_free(struct migrapg_execution_report *report)
{
    size_t index;

    for (index = 0; index < report->missing_count; ++index)
        free(report->missing_filenames[index]);
    free(report->missing_filenames);
    *report = (struct migrapg_execution_report) {0};
}

/**
 * Apply a directory as one coherent migration history. Local files are fully
 * validated before opening a database session. The history remains locked from
 * the point it is read until all pending migrations have been applied, and a
 * migration is never committed without its corresponding history record.
 *
 * This function owns every resource it creates and stops at the first failure.
 * It preserves structured diagnostics for its caller and always closes the
 * session, which is the final guarantee that the advisory lock is released.
 */
int
migrapg_execute(
    const char *migrations_path,
    const struct migrapg_connection_options *connection_options,
    struct migrapg_execution_report *report,
    struct migrapg_execution_error *error
)
{
    struct migrapg_migrations local = {0};
    struct migrapg_applied_migrations applied = {0};
    struct migrapg_pending_migrations pending = {0};
    struct migrapg_execution_error cleanup_error;
    char local_error[MIGRAPG_ERROR_SIZE];
    char connection_error[MIGRAPG_CONNECTION_ERROR_SIZE];
    PGconn *connection = NULL;
    size_t index;
    int locked = 0;
    int failed = 0;

    *report = (struct migrapg_execution_report) {0};
    migrapg_execution_error_reset(error);
    if (migrapg_migrations_read(migrations_path, &local, local_error) != 0) {
        migrapg_execution_error_set_local(
            error,
            MIGRAPG_STAGE_DISCOVERY,
            NULL,
            0,
            "%s",
            local_error
        );
        return -1;
    }

    connection = migrapg_connection_open(connection_options, connection_error);
    if (connection == NULL) {
        migrapg_execution_error_set_postgresql_message(
            error,
            MIGRAPG_STAGE_CONNECTION,
            NULL,
            connection_error
        );
        failed = 1;
        goto cleanup;
    }
    if (migrapg_lock_acquire(connection, error) != 0) {
        failed = 1;
        goto cleanup;
    }
    locked = 1;

    /* Keep the observed history stable until every pending file is recorded. */
    if (migrapg_state_initialize(connection, error) != 0
        || migrapg_state_load(connection, &applied, error) != 0
        || migrapg_reconcile(&local, &applied, &pending, error) != 0) {
        failed = 1;
        goto cleanup;
    }
    for (index = 0; index < pending.count; ++index) {
        if (migrapg_migration_execute(
                connection,
                &local.items[pending.indexes[index]],
                error
            ) != 0) {
            failed = 1;
            goto cleanup;
        }
    }

    /* Warning filenames must outlive the applied-history list. */
    report->missing_filenames = pending.missing_filenames;
    report->missing_count = pending.missing_count;
    pending.missing_filenames = NULL;
    pending.missing_count = 0;

cleanup:
    migrapg_pending_migrations_free(&pending);
    migrapg_applied_migrations_free(&applied);
    if (locked) {
        if (failed) {
            /* Preserve the primary error; PQfinish still releases the lock. */
            (void)migrapg_lock_release(connection, &cleanup_error);
        } else if (migrapg_lock_release(connection, error) != 0) {
            failed = 1;
        }
    }
    if (connection != NULL)
        PQfinish(connection);
    migrapg_migrations_free(&local);
    return failed ? -1 : 0;
}
