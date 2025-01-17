#include <stdbool.h>
#include <libpq-fe.h>
#include <stdlib.h>

#include "options.h"

#define PARAMS_ARRAY_SIZE 8

void check_connection(PGconn *conn)
{
    if (PQstatus(conn) != CONNECTION_OK) {
        fprintf(stderr, "Connection to database failed: %s", PQerrorMessage(conn));
        PQfinish(conn);
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv)
{
	struct migrapg_opts options;

    parse_options(argc, argv, &options);

    const char *keywords[5];
    const char *values[5];
    keywords[0] = "host";
    values[0] = options.host;
    keywords[1] = "port";
    values[1] = options.port;
    keywords[2] = "user";
    values[2] = options.username;
    keywords[3] = "password";
    values[3] = options.password;
    keywords[4] = "dbname";
    values[4] = options.dbname;
    keywords[5] = NULL;
    values[5] = NULL;

    // Connect to the database
    PGconn *conn = PQconnectdbParams(keywords, values, true);
    check_connection(conn);

    /*
    // Execute a query
    PGresult *res = PQexec(conn, "SELECT id, name FROM my_table");
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        fprintf(stderr, "Query failed: %s", PQerrorMessage(conn));
        PQclear(res);
        PQfinish(conn);
        exit(EXIT_FAILURE);
    }

    // Print query results
    int rows = PQntuples(res);
    int cols = PQnfields(res);
    printf("Number of rows: %d\n", rows);
    printf("Number of columns: %d\n", cols);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%s\t", PQgetvalue(res, i, j));
        }
        printf("\n");
    }

    // Clean up
    PQclear(res);
    */
    PQfinish(conn);

    return 0;
}
