#include "execution_error.h"

#include <errno.h>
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

/* Structured errors must outlive the libpq objects that supplied diagnostics. */
static void
test_reset_and_local_error(void)
{
    struct migrapg_execution_error error;

    memset(&error, 0xff, sizeof error);
    migrapg_execution_error_reset(&error);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_NONE);
    CHECK(error.stage == MIGRAPG_STAGE_NONE);
    CHECK(error.message[0] == '\0');

    migrapg_execution_error_set_local(
        &error,
        MIGRAPG_STAGE_DISCOVERY,
        "20260722_001_example.sql",
        ENOENT,
        "cannot open %s",
        "migration"
    );
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_LOCAL);
    CHECK(error.stage == MIGRAPG_STAGE_DISCOVERY);
    CHECK(error.system_errno == ENOENT);
    CHECK(strcmp(error.filename, "20260722_001_example.sql") == 0);
    CHECK(strcmp(error.message, "cannot open migration") == 0);
}

static void
test_checksum_error(void)
{
    struct migrapg_execution_error error;
    unsigned char expected[MIGRAPG_CHECKSUM_SIZE] = {0};
    unsigned char actual[MIGRAPG_CHECKSUM_SIZE] = {0};

    expected[0] = 0x12;
    actual[0] = 0x34;
    migrapg_execution_error_set_checksum(
        &error,
        "20260722_002_changed.sql",
        expected,
        actual
    );

    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_CHECKSUM);
    CHECK(error.stage == MIGRAPG_STAGE_VERIFY);
    CHECK(strcmp(error.filename, "20260722_002_changed.sql") == 0);
    CHECK(memcmp(error.expected_checksum, expected, sizeof expected) == 0);
    CHECK(memcmp(error.actual_checksum, actual, sizeof actual) == 0);
}

static void
test_stage_names(void)
{
    CHECK(strcmp(migrapg_execution_stage_name(MIGRAPG_STAGE_RECORD), "record") == 0);
    CHECK(strcmp(migrapg_execution_stage_name((enum migrapg_execution_stage)99), "unknown") == 0);
}

static void
test_rollback_error(void)
{
    struct migrapg_execution_error error;
    struct migrapg_execution_error rollback_error;

    migrapg_execution_error_set_local(
        &error,
        MIGRAPG_STAGE_EXECUTE,
        "failed.sql",
        0,
        "original failure"
    );
    migrapg_execution_error_set_local(
        &rollback_error,
        MIGRAPG_STAGE_ROLLBACK,
        "failed.sql",
        0,
        "rollback failure"
    );
    migrapg_execution_error_set_rollback(&error, &rollback_error);
    CHECK(error.rollback_failed);
    CHECK(strcmp(error.rollback_message, "rollback failure") == 0);
    CHECK(strcmp(error.message, "original failure") == 0);
}

static void
test_postgresql_message(void)
{
    struct migrapg_execution_error error;

    migrapg_execution_error_set_postgresql_message(
        &error,
        MIGRAPG_STAGE_CONNECTION,
        NULL,
        "connection refused\n"
    );
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_POSTGRESQL);
    CHECK(error.stage == MIGRAPG_STAGE_CONNECTION);
    CHECK(strcmp(error.message, "connection refused") == 0);
}

int
main(void)
{
    test_reset_and_local_error();
    test_checksum_error();
    test_stage_names();
    test_rollback_error();
    test_postgresql_message();
    return EXIT_SUCCESS;
}
