#ifndef MIGRAPG_EXECUTION_ERROR_H
#define MIGRAPG_EXECUTION_ERROR_H

#include <libpq-fe.h>

#include "migrations.h"

#define MIGRAPG_EXECUTION_ERROR_FILENAME_SIZE 256
#define MIGRAPG_EXECUTION_ERROR_SEVERITY_SIZE 32
#define MIGRAPG_EXECUTION_ERROR_SQLSTATE_SIZE 6
#define MIGRAPG_EXECUTION_ERROR_MESSAGE_SIZE 512
#define MIGRAPG_EXECUTION_ERROR_DETAIL_SIZE 512
#define MIGRAPG_EXECUTION_ERROR_HINT_SIZE 512
#define MIGRAPG_EXECUTION_ERROR_CONTEXT_SIZE 512

enum migrapg_execution_stage {
    MIGRAPG_STAGE_NONE,
    MIGRAPG_STAGE_DISCOVERY,
    MIGRAPG_STAGE_CONNECTION,
    MIGRAPG_STAGE_LOCK,
    MIGRAPG_STAGE_INITIALIZE,
    MIGRAPG_STAGE_LOAD,
    MIGRAPG_STAGE_VERIFY,
    MIGRAPG_STAGE_BEGIN,
    MIGRAPG_STAGE_EXECUTE,
    MIGRAPG_STAGE_RECORD,
    MIGRAPG_STAGE_COMMIT,
    MIGRAPG_STAGE_ROLLBACK,
    MIGRAPG_STAGE_UNLOCK,
};

enum migrapg_execution_error_kind {
    MIGRAPG_EXECUTION_ERROR_NONE,
    MIGRAPG_EXECUTION_ERROR_LOCAL,
    MIGRAPG_EXECUTION_ERROR_POSTGRESQL,
    MIGRAPG_EXECUTION_ERROR_CHECKSUM,
};

/* Structured failure data is retained separately from later CLI formatting. */
struct migrapg_execution_error {
    enum migrapg_execution_error_kind kind;
    enum migrapg_execution_stage stage;
    int system_errno;
    char filename[MIGRAPG_EXECUTION_ERROR_FILENAME_SIZE];
    char severity[MIGRAPG_EXECUTION_ERROR_SEVERITY_SIZE];
    char sqlstate[MIGRAPG_EXECUTION_ERROR_SQLSTATE_SIZE];
    char message[MIGRAPG_EXECUTION_ERROR_MESSAGE_SIZE];
    char detail[MIGRAPG_EXECUTION_ERROR_DETAIL_SIZE];
    char hint[MIGRAPG_EXECUTION_ERROR_HINT_SIZE];
    char context[MIGRAPG_EXECUTION_ERROR_CONTEXT_SIZE];
    int rollback_failed;
    char rollback_sqlstate[MIGRAPG_EXECUTION_ERROR_SQLSTATE_SIZE];
    char rollback_message[MIGRAPG_EXECUTION_ERROR_MESSAGE_SIZE];
    unsigned char expected_checksum[MIGRAPG_CHECKSUM_SIZE];
    unsigned char actual_checksum[MIGRAPG_CHECKSUM_SIZE];
};

void migrapg_execution_error_reset(struct migrapg_execution_error *error);

void migrapg_execution_error_set_local(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    int system_errno,
    const char *format,
    ...
);

void migrapg_execution_error_set_connection(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    const PGconn *connection
);

void migrapg_execution_error_set_postgresql_message(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    const char *message
);

void migrapg_execution_error_set_result(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    const PGresult *result
);

void migrapg_execution_error_set_checksum(
    struct migrapg_execution_error *error,
    const char *filename,
    const unsigned char expected[MIGRAPG_CHECKSUM_SIZE],
    const unsigned char actual[MIGRAPG_CHECKSUM_SIZE]
);

void migrapg_execution_error_set_rollback(
    struct migrapg_execution_error *error,
    const struct migrapg_execution_error *rollback_error
);

const char *migrapg_execution_stage_name(enum migrapg_execution_stage stage);

#endif
