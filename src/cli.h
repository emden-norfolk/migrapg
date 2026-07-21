#ifndef MIGRAPG_CLI_H
#define MIGRAPG_CLI_H

#include <stdio.h>

#include "execution_error.h"
#include "runner.h"

enum migrapg_exit_status {
    MIGRAPG_EXIT_SUCCESS = 0,
    MIGRAPG_EXIT_FAILURE = 1,
    MIGRAPG_EXIT_USAGE = 2,
};

/** Print one structured execution failure in a concise command-line form. */
void migrapg_cli_print_error(
    FILE *stream,
    const struct migrapg_execution_error *error
);

/** Print non-fatal warnings produced by a successful migration run. */
void migrapg_cli_print_warnings(
    FILE *stream,
    const struct migrapg_execution_report *report
);

#endif
