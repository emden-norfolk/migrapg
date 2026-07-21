#include "connection.h"
#include "lock.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(expression)                                                     \
    do {                                                                      \
        if (!(expression)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n",                    \
                __FILE__, __LINE__, #expression);                             \
            exit(EXIT_FAILURE);                                               \
        }                                                                     \
    } while (0)

static PGconn *
connect_test_database(const char *connection_string)
{
    const struct migrapg_connection_options options = {
        .connection_string = connection_string,
    };
    char error[MIGRAPG_CONNECTION_ERROR_SIZE];
    PGconn *connection = migrapg_connection_open(&options, error);

    if (connection == NULL) {
        fprintf(stderr, "connection failed: %s\n", error);
        exit(EXIT_FAILURE);
    }
    return connection;
}

int
main(void)
{
    const char *connection_string = getenv("MIGRAPG_TEST_CONNINFO");
    struct migrapg_execution_error error;
    PGconn *first;
    PGconn *second;
    int acquired;

    if (connection_string == NULL || connection_string[0] == '\0') {
        fprintf(stderr, "MIGRAPG_TEST_CONNINFO is not defined; skipping\n");
        return 77;
    }

    /* Independent sessions must contend on the same pg_advisory_lock key. */
    first = connect_test_database(connection_string);
    second = connect_test_database(connection_string);
    CHECK(migrapg_lock_acquire(first, &error) == 0);
    CHECK(migrapg_lock_try_acquire(second, &acquired, &error) == 0);
    CHECK(!acquired);

    CHECK(migrapg_lock_release(first, &error) == 0);
    CHECK(migrapg_lock_try_acquire(second, &acquired, &error) == 0);
    CHECK(acquired);
    CHECK(migrapg_lock_release(second, &error) == 0);

    /* PostgreSQL must also release the lock when its owning session closes. */
    CHECK(migrapg_lock_acquire(first, &error) == 0);
    PQfinish(first);
    CHECK(migrapg_lock_try_acquire(second, &acquired, &error) == 0);
    CHECK(acquired);
    CHECK(migrapg_lock_release(second, &error) == 0);
    PQfinish(second);
    return EXIT_SUCCESS;
}
