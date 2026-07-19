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

    fprintf(
        stderr,
        "migrapg: '%s' is not implemented yet\n",
        options.command == MIGRAPG_COMMAND_EXECUTE ? "execute" : "new"
    );

    return EXIT_SUCCESS;
}
