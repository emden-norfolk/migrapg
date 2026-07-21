#include "execution_error.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Capture diagnostics now so PGresult and PGconn may be released by callers. */
static void
copy_text(char *destination, size_t size, const char *source)
{
    size_t length;

    if (source == NULL)
        source = "";
    (void)snprintf(destination, size, "%s", source);
    length = strlen(destination);
    while (length > 0
        && (destination[length - 1] == '\n' || destination[length - 1] == '\r'))
        destination[--length] = '\0';
}

static void
set_common(
    struct migrapg_execution_error *error,
    enum migrapg_execution_error_kind kind,
    enum migrapg_execution_stage stage,
    const char *filename
)
{
    migrapg_execution_error_reset(error);
    error->kind = kind;
    error->stage = stage;
    copy_text(error->filename, sizeof error->filename, filename);
}

void
migrapg_execution_error_reset(struct migrapg_execution_error *error)
{
    *error = (struct migrapg_execution_error) {0};
}

void
migrapg_execution_error_set_local(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    int system_errno,
    const char *format,
    ...
)
{
    va_list arguments;

    set_common(error, MIGRAPG_EXECUTION_ERROR_LOCAL, stage, filename);
    error->system_errno = system_errno;
    va_start(arguments, format);
    (void)vsnprintf(error->message, sizeof error->message, format, arguments);
    va_end(arguments);
}

void
migrapg_execution_error_set_connection(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    const PGconn *connection
)
{
    set_common(error, MIGRAPG_EXECUTION_ERROR_POSTGRESQL, stage, filename);
    copy_text(
        error->message,
        sizeof error->message,
        connection == NULL ? NULL : PQerrorMessage(connection)
    );
}

void
migrapg_execution_error_set_postgresql_message(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    const char *message
)
{
    set_common(error, MIGRAPG_EXECUTION_ERROR_POSTGRESQL, stage, filename);
    copy_text(error->message, sizeof error->message, message);
}

static void
copy_result_field(
    char *destination,
    size_t size,
    const PGresult *result,
    int field
)
{
    copy_text(
        destination,
        size,
        result == NULL ? NULL : PQresultErrorField(result, field)
    );
}

void
migrapg_execution_error_set_result(
    struct migrapg_execution_error *error,
    enum migrapg_execution_stage stage,
    const char *filename,
    const PGresult *result
)
{
    set_common(error, MIGRAPG_EXECUTION_ERROR_POSTGRESQL, stage, filename);
    copy_result_field(
        error->severity,
        sizeof error->severity,
        result,
        PG_DIAG_SEVERITY_NONLOCALIZED
    );
    copy_result_field(
        error->sqlstate,
        sizeof error->sqlstate,
        result,
        PG_DIAG_SQLSTATE
    );
    copy_result_field(
        error->message,
        sizeof error->message,
        result,
        PG_DIAG_MESSAGE_PRIMARY
    );
    copy_result_field(
        error->detail,
        sizeof error->detail,
        result,
        PG_DIAG_MESSAGE_DETAIL
    );
    copy_result_field(
        error->hint,
        sizeof error->hint,
        result,
        PG_DIAG_MESSAGE_HINT
    );
    copy_result_field(
        error->context,
        sizeof error->context,
        result,
        PG_DIAG_CONTEXT
    );
}

void
migrapg_execution_error_set_checksum(
    struct migrapg_execution_error *error,
    const char *filename,
    const unsigned char expected[MIGRAPG_CHECKSUM_SIZE],
    const unsigned char actual[MIGRAPG_CHECKSUM_SIZE]
)
{
    set_common(
        error,
        MIGRAPG_EXECUTION_ERROR_CHECKSUM,
        MIGRAPG_STAGE_VERIFY,
        filename
    );
    memcpy(error->expected_checksum, expected, sizeof error->expected_checksum);
    memcpy(error->actual_checksum, actual, sizeof error->actual_checksum);
}

void
migrapg_execution_error_set_rollback(
    struct migrapg_execution_error *error,
    const struct migrapg_execution_error *rollback_error
)
{
    error->rollback_failed = 1;
    copy_text(
        error->rollback_sqlstate,
        sizeof error->rollback_sqlstate,
        rollback_error->sqlstate
    );
    copy_text(
        error->rollback_message,
        sizeof error->rollback_message,
        rollback_error->message
    );
}

const char *
migrapg_execution_stage_name(enum migrapg_execution_stage stage)
{
    switch (stage) {
    case MIGRAPG_STAGE_NONE:
        return "none";
    case MIGRAPG_STAGE_DISCOVERY:
        return "discovery";
    case MIGRAPG_STAGE_CONNECTION:
        return "connection";
    case MIGRAPG_STAGE_LOCK:
        return "lock";
    case MIGRAPG_STAGE_INITIALIZE:
        return "initialize";
    case MIGRAPG_STAGE_LOAD:
        return "load";
    case MIGRAPG_STAGE_VERIFY:
        return "verify";
    case MIGRAPG_STAGE_BEGIN:
        return "begin";
    case MIGRAPG_STAGE_EXECUTE:
        return "execute";
    case MIGRAPG_STAGE_RECORD:
        return "record";
    case MIGRAPG_STAGE_COMMIT:
        return "commit";
    case MIGRAPG_STAGE_ROLLBACK:
        return "rollback";
    case MIGRAPG_STAGE_UNLOCK:
        return "unlock";
    }
    return "unknown";
}
