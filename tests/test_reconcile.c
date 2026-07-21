#include "reconcile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expression)                                                     \
    do {                                                                      \
        if (!(expression)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n",                    \
                __FILE__, __LINE__, #expression);                             \
            exit(EXIT_FAILURE);                                               \
        }                                                                     \
    } while (0)

/** Verify pending, unchanged, and missing files using two sorted histories. */
static void
test_pending_and_unchanged(void)
{
    struct migrapg_migration local_items[] = {
        {.filename = "001_applied.sql", .checksum = {0x11}},
        {.filename = "002_pending.sql", .checksum = {0x22}},
        {.filename = "004_pending.sql", .checksum = {0x44}},
    };
    struct migrapg_applied_migration applied_items[] = {
        {.filename = "000_no_longer_local.sql", .checksum = {0x00}},
        {.filename = "001_applied.sql", .checksum = {0x11}},
        {.filename = "003_no_longer_local.sql", .checksum = {0x33}},
    };
    const struct migrapg_migrations local = {
        .items = local_items,
        .count = sizeof local_items / sizeof local_items[0],
    };
    const struct migrapg_applied_migrations applied = {
        .items = applied_items,
        .count = sizeof applied_items / sizeof applied_items[0],
    };
    struct migrapg_pending_migrations pending;
    struct migrapg_execution_error error;

    CHECK(migrapg_reconcile(&local, &applied, &pending, &error) == 0);
    CHECK(pending.count == 2);
    CHECK(pending.indexes[0] == 1);
    CHECK(pending.indexes[1] == 2);
    CHECK(pending.missing_count == 2);
    CHECK(strcmp(pending.missing_filenames[0], "000_no_longer_local.sql") == 0);
    CHECK(strcmp(pending.missing_filenames[1], "003_no_longer_local.sql") == 0);
    migrapg_pending_migrations_free(&pending);
    CHECK(pending.indexes == NULL);
    CHECK(pending.count == 0);
}

/** Verify that a matching filename with changed contents is rejected. */
static void
test_checksum_mismatch(void)
{
    struct migrapg_migration local_item = {
        .filename = "001_changed.sql",
        .checksum = {0xaa},
    };
    struct migrapg_applied_migration applied_item = {
        .filename = "001_changed.sql",
        .checksum = {0xbb},
    };
    const struct migrapg_migrations local = {
        .items = &local_item,
        .count = 1,
    };
    const struct migrapg_applied_migrations applied = {
        .items = &applied_item,
        .count = 1,
    };
    struct migrapg_pending_migrations pending;
    struct migrapg_execution_error error;

    CHECK(migrapg_reconcile(&local, &applied, &pending, &error) == -1);
    CHECK(pending.indexes == NULL);
    CHECK(pending.count == 0);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_CHECKSUM);
    CHECK(error.stage == MIGRAPG_STAGE_VERIFY);
    CHECK(strcmp(error.filename, "001_changed.sql") == 0);
    CHECK(error.expected_checksum[0] == 0xbb);
    CHECK(error.actual_checksum[0] == 0xaa);
}

/** Verify that two empty histories produce an empty reconciliation result. */
static void
test_empty_lists(void)
{
    const struct migrapg_migrations local = {0};
    const struct migrapg_applied_migrations applied = {0};
    struct migrapg_pending_migrations pending;
    struct migrapg_execution_error error;

    CHECK(migrapg_reconcile(&local, &applied, &pending, &error) == 0);
    CHECK(pending.indexes == NULL);
    CHECK(pending.count == 0);
    migrapg_pending_migrations_free(&pending);
}

/** Run isolated reconciliation scenarios. */
int
main(void)
{
    test_pending_and_unchanged();
    test_checksum_mismatch();
    test_empty_lists();
    return EXIT_SUCCESS;
}
