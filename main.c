#include <stdio.h>
#include <stdlib.h>
#include <libpq-fe.h>

void check_connection(PGconn *conn) {
    if (PQstatus(conn) != CONNECTION_OK) {
        fprintf(stderr, "Connection to database failed: %s", PQerrorMessage(conn));
        PQfinish(conn);
        exit(EXIT_FAILURE);
    }
}

int main() {
    const char *conninfo = "dbname=mydb user=myuser password=mypassword hostaddr=127.0.0.1 port=5432";

    // Connect to the database
    PGconn *conn = PQconnectdb(conninfo);
    check_connection(conn);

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
    PQfinish(conn);

    return 0;
}
