#ifndef MIGRAPG_CONNECTION_H
#define MIGRAPG_CONNECTION_H

#include <libpq-fe.h>

#define MIGRAPG_CONNECTION_ERROR_SIZE 512

enum migrapg_connection_password_mode {
    MIGRAPG_CONNECTION_PASSWORD_DEFAULT,
    MIGRAPG_CONNECTION_PASSWORD_PROMPT,
    MIGRAPG_CONNECTION_PASSWORD_NEVER,
};

struct migrapg_connection_options {
    const char *connection_string;
    const char *host;
    const char *port;
    const char *username;
    const char *dbname;
    enum migrapg_connection_password_mode password_mode;
};

/** Open a libpq connection, prompting for a password according to the mode. */
PGconn *migrapg_connection_open(
    const struct migrapg_connection_options *options,
    char error[MIGRAPG_CONNECTION_ERROR_SIZE]
);

#endif
