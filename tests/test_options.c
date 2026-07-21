#include "options.h"

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expression)                                                     \
    do {                                                                      \
        if (!(expression)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n",                    \
                __FILE__, __LINE__, #expression);                             \
            exit(EXIT_FAILURE);                                               \
        }                                                                     \
    } while (0)

static struct migrapg_options
parse(int argc, char **argv)
{
    struct migrapg_options options;

    /* getopt keeps process-global state, so reset it between test cases. */
    optind = 0;
    CHECK(migrapg_options_parse(argc, argv, &options) == MIGRAPG_PARSE_OK);
    return options;
}

static void
test_execute_defaults(void)
{
    char *argv[] = {"migrapg", "execute", NULL};
    const struct migrapg_options options = parse(2, argv);

    CHECK(options.command == MIGRAPG_COMMAND_EXECUTE);
    CHECK(strcmp(options.migrations_path, MIGRAPG_DEFAULT_MIGRATIONS_PATH) == 0);
}

/** Verify explicit connection fields and no-prompt policy are retained. */
static void
test_execute_connection_options(void)
{
    char *argv[] = {
        "migrapg", "-h", "localhost", "-p", "5432", "-U", "postgres",
        "-d", "example", "-w", "execute", "migrations", NULL,
    };
    const struct migrapg_options options = parse(12, argv);

    CHECK(options.command == MIGRAPG_COMMAND_EXECUTE);
    CHECK(strcmp(options.host, "localhost") == 0);
    CHECK(strcmp(options.port, "5432") == 0);
    CHECK(strcmp(options.username, "postgres") == 0);
    CHECK(strcmp(options.dbname, "example") == 0);
    CHECK(options.password_mode == MIGRAPG_PASSWORD_NEVER);
    CHECK(strcmp(options.migrations_path, "migrations") == 0);
}

/** Verify the password flags select the last policy specified. */
static void
test_password_prompt_option(void)
{
    char *argv[] = {"migrapg", "-w", "-W", "execute", NULL};
    const struct migrapg_options options = parse(4, argv);

    CHECK(options.password_mode == MIGRAPG_PASSWORD_PROMPT);
}

static void
test_connection_string(void)
{
    char *argv[] = {
        "migrapg", "--connection-string", "dbname=example", "execute", NULL,
    };
    const struct migrapg_options options = parse(4, argv);

    CHECK(strcmp(options.connection_string, "dbname=example") == 0);
}

static void
test_new(void)
{
    char *argv[] = {"migrapg", "new", "migrations", "add_users", NULL};
    const struct migrapg_options options = parse(4, argv);

    CHECK(options.command == MIGRAPG_COMMAND_NEW);
    CHECK(strcmp(options.migrations_path, "migrations") == 0);
    CHECK(strcmp(options.migration_name, "add_users") == 0);
}

int
main(void)
{
    test_execute_defaults();
    test_execute_connection_options();
    test_password_prompt_option();
    test_connection_string();
    test_new();
    return EXIT_SUCCESS;
}
