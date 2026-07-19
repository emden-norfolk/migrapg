#ifndef MIGRAPG_OPTIONS_H
#define MIGRAPG_OPTIONS_H

#include <stdio.h>

#define MIGRAPG_DEFAULT_MIGRATIONS_PATH "database/migrations"

enum migrapg_command {
    MIGRAPG_COMMAND_NONE,
    MIGRAPG_COMMAND_EXECUTE,
    MIGRAPG_COMMAND_NEW,
};

enum migrapg_password_mode {
    MIGRAPG_PASSWORD_DEFAULT,
    MIGRAPG_PASSWORD_PROMPT,
    MIGRAPG_PASSWORD_NEVER,
};

struct migrapg_options {
    enum migrapg_command command;
    enum migrapg_password_mode password_mode;
    const char *host;
    const char *port;
    const char *username;
    const char *dbname;
    const char *connection_string;
    const char *migrations_path;
    const char *migration_name;
};

enum migrapg_parse_result {
    MIGRAPG_PARSE_ERROR = -1,
    MIGRAPG_PARSE_OK = 0,
    MIGRAPG_PARSE_EXIT = 1,
};

enum migrapg_parse_result migrapg_options_parse(
    int argc,
    char **argv,
    struct migrapg_options *options
);
void migrapg_options_usage(FILE *stream, const char *program);

#endif
