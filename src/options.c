#include "options.h"

#include <getopt.h>
#include <stdio.h>
#include <string.h>

/* Global connection options precede validation of command-specific operands. */
enum {
    OPTION_HELP = 256,
};

static const struct option long_options[] = {
    {"host", required_argument, NULL, 'h'},
    {"port", required_argument, NULL, 'p'},
    {"username", required_argument, NULL, 'U'},
    {"dbname", required_argument, NULL, 'd'},
    {"password", no_argument, NULL, 'W'},
    {"no-password", no_argument, NULL, 'w'},
    {"connection-string", required_argument, NULL, 'c'},
    {"help", no_argument, NULL, OPTION_HELP},
    {"version", no_argument, NULL, 'V'},
    {NULL, 0, NULL, 0},
};

/** Print command, connection, and general option usage. */
void
migrapg_options_usage(FILE *stream, const char *program)
{
    fprintf(
        stream,
        "Usage:\n"
        "  %s [CONNECTION OPTIONS] execute [PATH]\n"
        "  %s [CONNECTION OPTIONS] new [PATH] NAME\n"
        "\n"
        "Commands:\n"
        "  execute                 Execute pending migrations\n"
        "  new                     Create a migration file\n"
        "\n"
        "Connection options:\n"
        "  -h, --host=HOST         Database server host or socket directory\n"
        "  -p, --port=PORT         Database server port\n"
        "  -U, --username=USER     Database user name\n"
        "  -d, --dbname=DBNAME     Database name\n"
        "  -c, --connection-string=CONNINFO\n"
        "                           libpq connection string\n"
        "  -W, --password          Force password prompt\n"
        "  -w, --no-password       Never prompt for a password\n"
        "\n"
        "General options:\n"
        "      --help              Show this help\n"
        "      --version           Show the version\n",
        program,
        program
    );
}

/** Validate command-specific operands after global options are consumed. */
static int
parse_command(
    int argc,
    char **argv,
    int first_operand,
    struct migrapg_options *options
)
{
    const int operand_count = argc - first_operand - 1;
    const char *command = argv[first_operand];

    if (strcmp(command, "execute") == 0) {
        options->command = MIGRAPG_COMMAND_EXECUTE;
        if (operand_count > 1) {
            fprintf(stderr, "migrapg: execute accepts at most one path\n");
            return -1;
        }
        if (operand_count == 1)
            options->migrations_path = argv[first_operand + 1];
        return 0;
    }

    if (strcmp(command, "new") == 0) {
        options->command = MIGRAPG_COMMAND_NEW;
        if (operand_count < 1 || operand_count > 2) {
            fprintf(stderr, "migrapg: new requires NAME and accepts an optional path\n");
            return -1;
        }
        if (operand_count == 2)
            options->migrations_path = argv[first_operand + 1];
        options->migration_name = argv[argc - 1];
        return 0;
    }

    fprintf(stderr, "migrapg: unknown command '%s'\n", command);
    return -1;
}

/** Parse global options and the selected command into an initialized result. */
enum migrapg_parse_result
migrapg_options_parse(int argc, char **argv, struct migrapg_options *options)
{
    int option;

    *options = (struct migrapg_options) {
        .migrations_path = MIGRAPG_DEFAULT_MIGRATIONS_PATH,
    };

    opterr = 0;
    while ((option = getopt_long(argc, argv, "+h:p:U:d:Wwc:", long_options, NULL)) != -1) {
        switch (option) {
        case 'h':
            options->host = optarg;
            break;
        case 'p':
            options->port = optarg;
            break;
        case 'U':
            options->username = optarg;
            break;
        case 'd':
            options->dbname = optarg;
            break;
        case 'W':
            options->password_mode = MIGRAPG_PASSWORD_PROMPT;
            break;
        case 'w':
            options->password_mode = MIGRAPG_PASSWORD_NEVER;
            break;
        case 'c':
            options->connection_string = optarg;
            break;
        case 'V':
            puts("migrapg 0.1.0");
            return MIGRAPG_PARSE_EXIT;
        case OPTION_HELP:
            migrapg_options_usage(stdout, argv[0]);
            return MIGRAPG_PARSE_EXIT;
        case '?':
            if (optopt != 0) {
                fprintf(stderr, "migrapg: invalid or incomplete option '-%c'\n", optopt);
            } else {
                fprintf(stderr, "migrapg: unrecognized option\n");
            }
            return MIGRAPG_PARSE_ERROR;
        default:
            return MIGRAPG_PARSE_ERROR;
        }
    }

    if (optind == argc) {
        fprintf(stderr, "migrapg: a command is required\n");
        return MIGRAPG_PARSE_ERROR;
    }

    if (parse_command(argc, argv, optind, options) != 0)
        return MIGRAPG_PARSE_ERROR;

    return MIGRAPG_PARSE_OK;
}
