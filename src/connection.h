#ifndef MIGRAPG_CONNECTION_H
#define MIGRAPG_CONNECTION_H

#include <libpq-fe.h>

#define MIGRAPG_CONNECTION_ERROR_SIZE 512

struct migrapg_connection_options {
    const char *connection_string;
    const char *host;
    const char *port;
    const char *username;
    const char *dbname;
};

PGconn *migrapg_connection_open(
    const struct migrapg_connection_options *options,
    char error[MIGRAPG_CONNECTION_ERROR_SIZE]
);

#endif
