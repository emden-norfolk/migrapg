#include "cli.h"
#include "connection.h"
#include "new_migration.h"
#include "options.h"
#include "runner.h"

#include <stdio.h>
#include <stdlib.h>

/** Translate the parsed CLI policy without coupling option parsing to libpq. */
static enum migrapg_connection_password_mode
connection_password_mode(enum migrapg_password_mode mode)
{
    switch (mode) {
    case MIGRAPG_PASSWORD_PROMPT:
        return MIGRAPG_CONNECTION_PASSWORD_PROMPT;
    case MIGRAPG_PASSWORD_NEVER:
        return MIGRAPG_CONNECTION_PASSWORD_NEVER;
    case MIGRAPG_PASSWORD_DEFAULT:
        return MIGRAPG_CONNECTION_PASSWORD_DEFAULT;
    }
    return MIGRAPG_CONNECTION_PASSWORD_DEFAULT;
}

/** Parse the command line and dispatch to the selected user-facing command. */
int
main(int argc, char **argv)
{
    struct migrapg_options options;
    const enum migrapg_parse_result result =
        migrapg_options_parse(argc, argv, &options);

    if (result == MIGRAPG_PARSE_EXIT)
        return MIGRAPG_EXIT_SUCCESS;
    if (result == MIGRAPG_PARSE_ERROR) {
        migrapg_options_usage(stderr, argv[0]);
        return MIGRAPG_EXIT_USAGE;
    }

    if (options.command == MIGRAPG_COMMAND_EXECUTE) {
        const struct migrapg_connection_options connection_options = {
            .connection_string = options.connection_string,
            .host = options.host,
            .port = options.port,
            .username = options.username,
            .dbname = options.dbname,
            .password_mode = connection_password_mode(options.password_mode),
        };
        struct migrapg_execution_error error;
        struct migrapg_execution_report report;

        if (migrapg_execute(
                options.migrations_path,
                &connection_options,
                &report,
                &error
            ) != 0) {
            migrapg_cli_print_error(stderr, &error);
            migrapg_execution_report_free(&report);
            return MIGRAPG_EXIT_FAILURE;
        }
        migrapg_cli_print_warnings(stderr, &report);
        migrapg_execution_report_free(&report);
        return MIGRAPG_EXIT_SUCCESS;
    }

    if (options.command == MIGRAPG_COMMAND_NEW) {
        char created_path[MIGRAPG_NEW_PATH_SIZE];
        char error[MIGRAPG_NEW_ERROR_SIZE];

        if (migrapg_new_migration(
                options.migrations_path,
                options.migration_name,
                created_path,
                error
            ) != 0) {
            fprintf(stderr, "migrapg: new: %s\n", error);
            return MIGRAPG_EXIT_FAILURE;
        }
        puts(created_path);
        return MIGRAPG_EXIT_SUCCESS;
    }

    return MIGRAPG_EXIT_USAGE;
}
