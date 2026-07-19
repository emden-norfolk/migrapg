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
        struct migrapg_migrations migrations;
        char error[MIGRAPG_ERROR_SIZE];

        if (migrapg_migrations_read(
                options.migrations_path,
                &migrations,
                error
            ) != 0) {
            fprintf(stderr, "migrapg: %s\n", error);
            return EXIT_FAILURE;
        }
        fprintf(
            stderr,
            "migrapg: discovered %zu migration%s; execution is not implemented yet\n",
            migrations.count,
            migrations.count == 1 ? "" : "s"
        );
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
