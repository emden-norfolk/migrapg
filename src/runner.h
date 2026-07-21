#ifndef MIGRAPG_RUNNER_H
#define MIGRAPG_RUNNER_H

#include "connection.h"
#include "execution_error.h"

int migrapg_execute(
    const char *migrations_path,
    const struct migrapg_connection_options *connection_options,
    struct migrapg_execution_error *error
);

#endif
