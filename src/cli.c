#include "cli.h"

#include <stddef.h>

/** Print a raw SHA-256 checksum as lowercase hexadecimal for human comparison. */
static void
print_checksum(
    FILE *stream,
    const unsigned char checksum[MIGRAPG_CHECKSUM_SIZE]
)
{
    size_t index;

    for (index = 0; index < MIGRAPG_CHECKSUM_SIZE; ++index)
        (void)fprintf(stream, "%02x", checksum[index]);
}

/** Print one structured failure without requiring its original libpq objects. */
void
migrapg_cli_print_error(
    FILE *stream,
    const struct migrapg_execution_error *error
)
{
    (void)fprintf(stream, "migrapg: %s", migrapg_execution_stage_name(error->stage));
    if (error->filename[0] != '\0')
        (void)fprintf(stream, ": %s", error->filename);

    if (error->kind == MIGRAPG_EXECUTION_ERROR_CHECKSUM) {
        (void)fprintf(stream, ": migration differs from its recorded checksum\n");
        (void)fprintf(stream, "  recorded: ");
        print_checksum(stream, error->expected_checksum);
        (void)fprintf(stream, "\n  current:  ");
        print_checksum(stream, error->actual_checksum);
        (void)fputc('\n', stream);
    } else {
        (void)fprintf(
            stream,
            ": %s",
            error->message[0] == '\0' ? "unknown failure" : error->message
        );
        if (error->sqlstate[0] != '\0')
            (void)fprintf(stream, " (SQLSTATE %s)", error->sqlstate);
        (void)fputc('\n', stream);
        if (error->detail[0] != '\0')
            (void)fprintf(stream, "  detail: %s\n", error->detail);
        if (error->hint[0] != '\0')
            (void)fprintf(stream, "  hint: %s\n", error->hint);
    }
    if (error->rollback_failed) {
        (void)fprintf(
            stream,
            "  rollback also failed: %s",
            error->rollback_message
        );
        if (error->rollback_sqlstate[0] != '\0') {
            (void)fprintf(
                stream,
                " (SQLSTATE %s)",
                error->rollback_sqlstate
            );
        }
        (void)fputc('\n', stream);
    }
}

/** Warn when recorded migrations cannot be verified because files are absent. */
void
migrapg_cli_print_warnings(
    FILE *stream,
    const struct migrapg_execution_report *report
)
{
    size_t index;

    for (index = 0; index < report->missing_count; ++index) {
        (void)fprintf(
            stream,
            "migrapg: warning: applied migration is missing locally: %s\n",
            report->missing_filenames[index]
        );
    }
}
