#define _POSIX_C_SOURCE 200809L

#include "cli.h"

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

/** Verify checksum failures include the filename and both complete hashes. */
static void
test_checksum_error(void)
{
    struct migrapg_execution_error error;
    unsigned char recorded[MIGRAPG_CHECKSUM_SIZE] = {0x11};
    unsigned char current[MIGRAPG_CHECKSUM_SIZE] = {0x22};
    char *output = NULL;
    size_t output_size = 0;
    FILE *stream = open_memstream(&output, &output_size);

    CHECK(stream != NULL);
    migrapg_execution_error_set_checksum(
        &error,
        "001_changed.sql",
        recorded,
        current
    );
    migrapg_cli_print_error(stream, &error);
    CHECK(fclose(stream) == 0);
    CHECK(output_size > 0);
    CHECK(strstr(output, "001_changed.sql") != NULL);
    CHECK(strstr(output, "recorded: 11000000") != NULL);
    CHECK(strstr(output, "current:  22000000") != NULL);
    free(output);
}

/** Verify PostgreSQL diagnostics and rollback failures remain readable. */
static void
test_postgresql_error(void)
{
    struct migrapg_execution_error error = {
        .kind = MIGRAPG_EXECUTION_ERROR_POSTGRESQL,
        .stage = MIGRAPG_STAGE_EXECUTE,
        .filename = "002_failure.sql",
        .sqlstate = "22012",
        .message = "division by zero",
        .detail = "test detail",
        .hint = "test hint",
        .rollback_failed = 1,
        .rollback_sqlstate = "08006",
        .rollback_message = "connection lost",
    };
    char *output = NULL;
    size_t output_size = 0;
    FILE *stream = open_memstream(&output, &output_size);

    CHECK(stream != NULL);
    migrapg_cli_print_error(stream, &error);
    CHECK(fclose(stream) == 0);
    CHECK(strstr(output, "division by zero (SQLSTATE 22012)") != NULL);
    CHECK(strstr(output, "detail: test detail") != NULL);
    CHECK(strstr(output, "hint: test hint") != NULL);
    CHECK(strstr(output, "rollback also failed: connection lost") != NULL);
    free(output);
}

/** Verify missing historical files are reported as warnings rather than errors. */
static void
test_warnings(void)
{
    char *filenames[] = {"001_missing.sql"};
    const struct migrapg_execution_report report = {
        .missing_filenames = filenames,
        .missing_count = 1,
    };
    char *output = NULL;
    size_t output_size = 0;
    FILE *stream = open_memstream(&output, &output_size);

    CHECK(stream != NULL);
    migrapg_cli_print_warnings(stream, &report);
    CHECK(fclose(stream) == 0);
    CHECK(strstr(output, "warning") != NULL);
    CHECK(strstr(output, "001_missing.sql") != NULL);
    free(output);
}

/** Verify stable status values and all user-facing diagnostic formats. */
int
main(void)
{
    CHECK(MIGRAPG_EXIT_SUCCESS == 0);
    CHECK(MIGRAPG_EXIT_FAILURE == 1);
    CHECK(MIGRAPG_EXIT_USAGE == 2);
    test_checksum_error();
    test_postgresql_error();
    test_warnings();
    return EXIT_SUCCESS;
}
