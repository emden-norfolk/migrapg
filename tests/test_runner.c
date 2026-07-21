#define _POSIX_C_SOURCE 200809L

#include "connection.h"
#include "execution_error.h"
#include "lock.h"
#include "runner.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(expression)                                                     \
    do {                                                                      \
        if (!(expression)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n",                    \
                __FILE__, __LINE__, #expression);                             \
            exit(EXIT_FAILURE);                                               \
        }                                                                     \
    } while (0)

/** Open an independent connection to the explicitly configured test database. */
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

/** Execute a test query and return its result after checking the expected status. */
static PGresult *
execute(PGconn *connection, const char *query, ExecStatusType expected)
{
    PGresult *result = PQexec(connection, query);

    if (result == NULL || PQresultStatus(result) != expected) {
        fprintf(stderr, "test query failed: %s", PQerrorMessage(connection));
        PQclear(result);
        exit(EXIT_FAILURE);
    }
    return result;
}

/** Assert that a scalar count query returns the expected decimal value. */
static void
check_count(PGconn *connection, const char *query, const char *expected)
{
    PGresult *result = execute(connection, query, PGRES_TUPLES_OK);

    CHECK(PQntuples(result) == 1);
    CHECK(PQnfields(result) == 1);
    CHECK(strcmp(PQgetvalue(result, 0, 0), expected) == 0);
    PQclear(result);
}

/** Restore the shared test database to an empty state while holding migrapg's lock. */
static void
reset_database(PGconn *connection)
{
    struct migrapg_execution_error error;

    CHECK(migrapg_lock_acquire(connection, &error) == 0);
    PQclear(execute(
        connection,
        "DROP SCHEMA IF EXISTS migrapg CASCADE;"
        "DROP TABLE IF EXISTS migrapg_runner_test;"
        "DROP TABLE IF EXISTS migrapg_runner_rollback_test;"
        "DROP TABLE IF EXISTS migrapg_runner_concurrency_test",
        PGRES_COMMAND_OK
    ));
    CHECK(migrapg_lock_release(connection, &error) == 0);
}

/** Copy one committed SQL fixture into a writable temporary directory. */
static void
copy_file(const char *source_directory, const char *target_directory, const char *name)
{
    char source[512];
    char target[512];
    unsigned char buffer[4096];
    ssize_t amount;
    int input;
    int output;

    CHECK(snprintf(source, sizeof source, "%s/%s", source_directory, name)
        < (int)sizeof source);
    CHECK(snprintf(target, sizeof target, "%s/%s", target_directory, name)
        < (int)sizeof target);
    input = open(source, O_RDONLY | O_CLOEXEC);
    CHECK(input != -1);
    output = open(target, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    CHECK(output != -1);
    while ((amount = read(input, buffer, sizeof buffer)) > 0) {
        size_t offset = 0;

        while (offset < (size_t)amount) {
            const ssize_t written =
                write(output, buffer + offset, (size_t)amount - offset);

            CHECK(written > 0);
            offset += (size_t)written;
        }
    }
    CHECK(amount == 0);
    CHECK(close(input) == 0);
    CHECK(close(output) == 0);
}

/** Append text to a copied fixture so its checksum differs from the applied file. */
static void
append_text(const char *directory, const char *name, const char *text)
{
    char path[512];
    const size_t size = strlen(text);
    size_t offset = 0;
    int file;

    CHECK(snprintf(path, sizeof path, "%s/%s", directory, name)
        < (int)sizeof path);
    file = open(path, O_WRONLY | O_APPEND | O_CLOEXEC);
    CHECK(file != -1);
    while (offset < size) {
        const ssize_t amount = write(file, text + offset, size - offset);

        CHECK(amount > 0);
        offset += (size_t)amount;
    }
    CHECK(close(file) == 0);
}

/** Verify first execution, repeat execution, and modified-file rejection. */
static void
test_success_repeat_and_checksum(
    const char *connection_string,
    const char *success_directory,
    PGconn *inspection_connection
)
{
    const struct migrapg_connection_options options = {
        .connection_string = connection_string,
    };
    struct migrapg_execution_error error;
    char changed_directory[] = "/tmp/migrapg-runner-XXXXXX";
    char path[512];

    reset_database(inspection_connection);
    CHECK(migrapg_execute(success_directory, &options, &error) == 0);
    check_count(inspection_connection, "SELECT count(*) FROM migrapg.migrations", "2");
    check_count(inspection_connection, "SELECT count(*) FROM migrapg_runner_test", "1");

    /* Repeating a run must observe its records rather than execute SQL again. */
    CHECK(migrapg_execute(success_directory, &options, &error) == 0);
    check_count(inspection_connection, "SELECT count(*) FROM migrapg.migrations", "2");
    check_count(inspection_connection, "SELECT count(*) FROM migrapg_runner_test", "1");

    CHECK(mkdtemp(changed_directory) != NULL);
    copy_file(success_directory, changed_directory, "001_create_table.sql");
    copy_file(success_directory, changed_directory, "002_insert_row.sql");
    append_text(changed_directory, "002_insert_row.sql", "\n-- changed\n");
    CHECK(migrapg_execute(changed_directory, &options, &error) == -1);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_CHECKSUM);
    CHECK(error.stage == MIGRAPG_STAGE_VERIFY);
    CHECK(strcmp(error.filename, "002_insert_row.sql") == 0);
    check_count(inspection_connection, "SELECT count(*) FROM migrapg.migrations", "2");
    check_count(inspection_connection, "SELECT count(*) FROM migrapg_runner_test", "1");

    CHECK(snprintf(path, sizeof path, "%s/001_create_table.sql", changed_directory)
        < (int)sizeof path);
    CHECK(unlink(path) == 0);
    CHECK(snprintf(path, sizeof path, "%s/002_insert_row.sql", changed_directory)
        < (int)sizeof path);
    CHECK(unlink(path) == 0);
    CHECK(rmdir(changed_directory) == 0);
}

/** Verify that failing SQL rolls back its effects and migration-history record. */
static void
test_sql_failure(
    const char *connection_string,
    const char *failure_directory,
    PGconn *inspection_connection
)
{
    const struct migrapg_connection_options options = {
        .connection_string = connection_string,
    };
    struct migrapg_execution_error error;

    reset_database(inspection_connection);
    CHECK(migrapg_execute(failure_directory, &options, &error) == -1);
    CHECK(error.kind == MIGRAPG_EXECUTION_ERROR_POSTGRESQL);
    CHECK(error.stage == MIGRAPG_STAGE_EXECUTE);
    CHECK(strcmp(error.filename, "001_rollback.sql") == 0);
    CHECK(strcmp(error.sqlstate, "22012") == 0);
    check_count(inspection_connection, "SELECT count(*) FROM migrapg.migrations", "0");
    check_count(
        inspection_connection,
        "SELECT count(*) FROM pg_catalog.pg_class "
        "WHERE oid = to_regclass('migrapg_runner_rollback_test')",
        "0"
    );
}

/** Launch two real migrapg processes together and require both to succeed. */
static void
run_concurrently(
    const char *program,
    const char *connection_string,
    const char *migrations_path
)
{
    int start_pipe[2];
    pid_t children[2];
    size_t index;

    CHECK(pipe(start_pipe) == 0);
    for (index = 0; index < 2; ++index) {
        children[index] = fork();
        CHECK(children[index] != -1);
        if (children[index] == 0) {
            char start;

            CHECK(close(start_pipe[1]) == 0);
            if (read(start_pipe[0], &start, 1) != 1)
                _exit(126);
            CHECK(close(start_pipe[0]) == 0);
            execl(
                program,
                program,
                "-c",
                connection_string,
                "execute",
                migrations_path,
                (char *)NULL
            );
            _exit(127);
        }
    }
    CHECK(close(start_pipe[0]) == 0);
    CHECK(write(start_pipe[1], "xx", 2) == 2);
    CHECK(close(start_pipe[1]) == 0);

    for (index = 0; index < 2; ++index) {
        int status;
        pid_t result;

        do {
            result = waitpid(children[index], &status, 0);
        } while (result == -1 && errno == EINTR);
        CHECK(result == children[index]);
        CHECK(WIFEXITED(status));
        CHECK(WEXITSTATUS(status) == 0);
    }
}

/** Verify that concurrent CLI processes apply a migration only once. */
static void
test_concurrent_processes(
    const char *program,
    const char *connection_string,
    const char *concurrency_directory,
    PGconn *inspection_connection
)
{
    reset_database(inspection_connection);
    PQclear(execute(
        inspection_connection,
        "CREATE TABLE migrapg_runner_concurrency_test "
        "(value integer PRIMARY KEY)",
        PGRES_COMMAND_OK
    ));

    run_concurrently(program, connection_string, concurrency_directory);
    check_count(inspection_connection, "SELECT count(*) FROM migrapg.migrations", "1");
    check_count(
        inspection_connection,
        "SELECT count(*) FROM migrapg_runner_concurrency_test",
        "1"
    );
}

/** Run end-to-end scenarios using the fixture directory and CLI supplied by Meson. */
int
main(int argc, char **argv)
{
    const char *connection_string = getenv("MIGRAPG_TEST_CONNINFO");
    char success_directory[512];
    char failure_directory[512];
    char concurrency_directory[512];
    PGconn *inspection_connection;

    CHECK(argc == 3);
    if (connection_string == NULL || connection_string[0] == '\0') {
        fprintf(stderr, "MIGRAPG_TEST_CONNINFO is not defined; skipping\n");
        return 77;
    }
    CHECK(snprintf(
        success_directory,
        sizeof success_directory,
        "%s/success",
        argv[1]
    ) < (int)sizeof success_directory);
    CHECK(snprintf(
        failure_directory,
        sizeof failure_directory,
        "%s/failure",
        argv[1]
    ) < (int)sizeof failure_directory);
    CHECK(snprintf(
        concurrency_directory,
        sizeof concurrency_directory,
        "%s/concurrency",
        argv[1]
    ) < (int)sizeof concurrency_directory);

    inspection_connection = connect_test_database(connection_string);
    test_success_repeat_and_checksum(
        connection_string,
        success_directory,
        inspection_connection
    );
    test_sql_failure(
        connection_string,
        failure_directory,
        inspection_connection
    );
    test_concurrent_processes(
        argv[2],
        connection_string,
        concurrency_directory,
        inspection_connection
    );
    reset_database(inspection_connection);
    PQfinish(inspection_connection);
    return EXIT_SUCCESS;
}
