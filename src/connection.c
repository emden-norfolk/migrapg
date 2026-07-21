#include "connection.h"

#include <stdio.h>
#include <string.h>

static void
copy_error(char error[MIGRAPG_CONNECTION_ERROR_SIZE], const char *message)
{
    size_t length;

    (void)snprintf(error, MIGRAPG_CONNECTION_ERROR_SIZE, "%s", message);
    length = strlen(error);
    while (length > 0 && (error[length - 1] == '\n' || error[length - 1] == '\r'))
        error[--length] = '\0';
}

PGconn *
migrapg_connection_open(
    const struct migrapg_connection_options *options,
    char error[MIGRAPG_CONNECTION_ERROR_SIZE]
)
{
    /* The later explicit options override values expanded from conninfo. */
    const char *keywords[] = {
        "dbname",
        "host",
        "port",
        "user",
        "dbname",
        "application_name",
        NULL,
    };
    const char *values[] = {
        options->connection_string,
        options->host,
        options->port,
        options->username,
        options->dbname,
        "migrapg",
        NULL,
    };
    PGconn *connection;

    error[0] = '\0';
    connection = PQconnectdbParams(keywords, values, 1);
    if (connection == NULL) {
        copy_error(error, "libpq could not allocate a connection");
        return NULL;
    }
    if (PQstatus(connection) != CONNECTION_OK) {
        copy_error(error, PQerrorMessage(connection));
        PQfinish(connection);
        return NULL;
    }

    return connection;
}
