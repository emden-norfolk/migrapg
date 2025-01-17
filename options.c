#include <getopt.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>

#include "options.h"

/**
 * Parse long options.
 *
 * https://www.gnu.org/software/libc/manual/html_node/Getopt-Long-Option-Example.html
 */
void parse_options(int argc, char **argv, struct migrapg_opts *options)
{
    int c;

    // Initialise options.
    memset(options, 0, sizeof *options);

    while (1) {
        static struct option long_options[] =
        {
            {"dbname", required_argument, 0, 'd'},
            {"host", required_argument, 0, 'h'},
            {"port", required_argument, 0, 'p'},
            {"username", required_argument, 0, 'U'},
            {"no-password", no_argument, 0, 'w'},
            {"password", no_argument, 0, 'W'},
            {0, 0, 0, 0}
        };

        int option_index = 0;

        c = getopt_long(argc, argv, "wWd:h:p:U:", long_options, &option_index);

        /* Detect the end of the options. */
        if (c == -1)
            break;

        switch (c) {
            case 0:
                /* If this option set a flag, do nothing else now. */
                if (long_options[option_index].flag != 0)
                    break;
                printf("option %s", long_options[option_index].name);
                if (optarg)
                    printf(" with arg %s", optarg);
                printf("\n");
                break;

            case 'w':
                puts ("option -w\n");
                break;

            case 'W':
                puts ("option -W\n");
                options->password = getpass("Password: ");
                break;

            case 'h':
                printf ("option -h with value `%s'\n", optarg);
                options->host = strdup(optarg);
                // TODO Check for error.
                break;

            case 'p':
                printf ("option -p with value `%s'\n", optarg);
                options->port = strdup(optarg);
                break;

            case 'U':
                printf ("option -U with value `%s'\n", optarg);
                options->username = strdup(optarg);
                break;

            case 'd':
                printf ("option -d with value `%s'\n", optarg);
                options->dbname = strdup(optarg);
                break;

            case '?':
                /* getopt_long already printed an error message. */
                break;

            default:
                abort();
        }
    }

    /* Print any remaining command line arguments (not options). */
    /*
    if (optind < argc) {
        printf("non-option ARGV-elements: ");
        while (optind < argc)
            printf("%s ", argv[optind++]);
        putchar('\n');
    }
    */
}

