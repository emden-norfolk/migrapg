#include "connection.h"
#include "options.h"
#include "runner.h"

#include <stdio.h>
#include <stdlib.h>

int
main(int argc, char **argv)
{
    struct migrapg_options options;
    const enum migrapg_parse_result result =
        migrapg_options_parse(argc, argv, &options);

    if (result == MIGRAPG_PARSE_EXIT)
        return EXIT_SUCCESS;
    if (result == MIGRAPG_PARSE_ERROR) {
        migrapg_options_usage(stderr, argv[0]);
        return EXIT_FAILURE;
    }

    if (options.command == MIGRAPG_COMMAND_EXECUTE) {
        const struct migrapg_connection_options connection_options = {
            .connection_string = options.connection_string,
            .host = options.host,
            .port = options.port,
            .username = options.username,
            .dbname = options.dbname,
        };
        struct migrapg_execution_error error;

        if (migrapg_execute(
                options.migrations_path,
                &connection_options,
                &error
            ) != 0) {
            fprintf(
                stderr,
                "migrapg: %s%s%s: %s\n",
                migrapg_execution_stage_name(error.stage),
                error.filename[0] == '\0' ? "" : " failed for ",
                error.filename,
                error.message[0] == '\0'
                    ? "migration checksum differs from its recorded value"
                    : error.message
            );
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    fprintf(
        stderr,
        "migrapg: '%s' is not implemented yet\n",
        "new"
    );

    return EXIT_SUCCESS;
}
