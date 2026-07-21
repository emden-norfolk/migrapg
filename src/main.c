#include "connection.h"
#include "migrations.h"
#include "options.h"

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
        struct migrapg_migrations migrations;
        char migration_error[MIGRAPG_ERROR_SIZE];
        char connection_error[MIGRAPG_CONNECTION_ERROR_SIZE];
        PGconn *connection;

        /* Reject local migration errors before opening a database session. */
        if (migrapg_migrations_read(
                options.migrations_path,
                &migrations,
                migration_error
            ) != 0) {
            fprintf(stderr, "migrapg: %s\n", migration_error);
            return EXIT_FAILURE;
        }
        connection = migrapg_connection_open(
            &connection_options,
            connection_error
        );
        if (connection == NULL) {
            fprintf(stderr, "migrapg: connection failed: %s\n", connection_error);
            migrapg_migrations_free(&migrations);
            return EXIT_FAILURE;
        }
        fprintf(
            stderr,
            "migrapg: connected to database '%s' as user '%s'; "
            "discovered %zu migration%s; execution is not implemented yet\n",
            PQdb(connection),
            PQuser(connection),
            migrations.count,
            migrations.count == 1 ? "" : "s"
        );
        PQfinish(connection);
        migrapg_migrations_free(&migrations);
        return EXIT_SUCCESS;
    }

    fprintf(
        stderr,
        "migrapg: '%s' is not implemented yet\n",
        "new"
    );

    return EXIT_SUCCESS;
}
