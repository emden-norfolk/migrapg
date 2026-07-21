#include "connection.h"

#include <stdio.h>
#include <stdlib.h>

int
main(void)
{
    const char *connection_string = getenv("MIGRAPG_TEST_CONNINFO");
    struct migrapg_connection_options options;
    char error[MIGRAPG_CONNECTION_ERROR_SIZE];
    PGconn *connection;
    PGresult *result;

    /* Database tests are opt-in so unit tests cannot target an inferred database. */
    if (connection_string == NULL || connection_string[0] == '\0') {
        fprintf(stderr, "MIGRAPG_TEST_CONNINFO is not defined; skipping\n");
        return 77;
    }

    options = (struct migrapg_connection_options) {
        .connection_string = connection_string,
    };
    connection = migrapg_connection_open(&options, error);
    if (connection == NULL) {
        fprintf(stderr, "connection failed: %s\n", error);
        return EXIT_FAILURE;
    }

    result = PQexec(connection, "SELECT current_user, current_database()");
    if (PQresultStatus(result) != PGRES_TUPLES_OK
        || PQntuples(result) != 1
        || PQnfields(result) != 2) {
        fprintf(stderr, "test query failed: %s", PQerrorMessage(connection));
        PQclear(result);
        PQfinish(connection);
        return EXIT_FAILURE;
    }

    printf(
        "connected to database '%s' as user '%s'\n",
        PQgetvalue(result, 0, 1),
        PQgetvalue(result, 0, 0)
    );
    PQclear(result);
    PQfinish(connection);
    return EXIT_SUCCESS;
}
