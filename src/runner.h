#ifndef MIGRAPG_RUNNER_H
#define MIGRAPG_RUNNER_H

#include <stddef.h>

#include "connection.h"
#include "execution_error.h"

struct migrapg_execution_report {
    char **missing_filenames;
    size_t missing_count;
};

/** Release non-fatal information returned by a migration run. */
void migrapg_execution_report_free(struct migrapg_execution_report *report);

/** Apply a migration directory and return diagnostics and non-fatal warnings. */
int migrapg_execute(
    const char *migrations_path,
    const struct migrapg_connection_options *connection_options,
    struct migrapg_execution_report *report,
    struct migrapg_execution_error *error
);

#endif
