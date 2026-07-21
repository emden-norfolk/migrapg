#define _POSIX_C_SOURCE 200809L

#include "connection.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define MIGRAPG_PASSWORD_SIZE 1024

/** Copy a libpq or local error while removing its trailing line ending. */
static void
copy_error(char error[MIGRAPG_CONNECTION_ERROR_SIZE], const char *message)
{
    size_t length;

    (void)snprintf(error, MIGRAPG_CONNECTION_ERROR_SIZE, "%s", message);
    length = strlen(error);
    while (length > 0 && (error[length - 1] == '\n' || error[length - 1] == '\r'))
        error[--length] = '\0';
}

/** Erase a password through a volatile pointer so the writes are retained. */
static void
clear_password(char *password, size_t size)
{
    volatile unsigned char *cursor = (volatile unsigned char *)password;

    while (size-- > 0)
        *cursor++ = 0;
}

/** Read a password from the controlling terminal without echoing it. */
static int
prompt_password(
    char password[MIGRAPG_PASSWORD_SIZE],
    char error[MIGRAPG_CONNECTION_ERROR_SIZE]
)
{
    FILE *terminal;
    int descriptor;
    struct termios original;
    struct termios hidden;
    int saved_errno;

    terminal = fopen("/dev/tty", "r+");
    if (terminal == NULL) {
        (void)snprintf(error, MIGRAPG_CONNECTION_ERROR_SIZE,
            "could not open controlling terminal for password prompt: %s",
            strerror(errno));
        return -1;
    }
    descriptor = fileno(terminal);
    if (tcgetattr(descriptor, &original) != 0) {
        saved_errno = errno;
        (void)fclose(terminal);
        (void)snprintf(error, MIGRAPG_CONNECTION_ERROR_SIZE,
            "could not configure password prompt: %s", strerror(saved_errno));
        return -1;
    }

    hidden = original;
    hidden.c_lflag &= (tcflag_t)~ECHO;
    (void)fputs("Password: ", terminal);
    (void)fflush(terminal);
    if (tcsetattr(descriptor, TCSAFLUSH, &hidden) != 0) {
        saved_errno = errno;
        (void)fclose(terminal);
        (void)snprintf(error, MIGRAPG_CONNECTION_ERROR_SIZE,
            "could not hide password input: %s", strerror(saved_errno));
        return -1;
    }

    if (fgets(password, MIGRAPG_PASSWORD_SIZE, terminal) == NULL) {
        saved_errno = errno;
        (void)tcsetattr(descriptor, TCSAFLUSH, &original);
        (void)fputc('\n', terminal);
        (void)fclose(terminal);
        copy_error(error, saved_errno == 0
            ? "could not read password from controlling terminal"
            : strerror(saved_errno));
        return -1;
    }
    (void)tcsetattr(descriptor, TCSAFLUSH, &original);
    (void)fputc('\n', terminal);
    (void)fclose(terminal);
    password[strcspn(password, "\r\n")] = '\0';
    return 0;
}

/** Attempt one connection, optionally overriding libpq credentials. */
static PGconn *
connect_once(
    const struct migrapg_connection_options *options,
    const char *password
)
{
    /* Later explicit values override fields expanded from conninfo. */
    const char *keywords[] = {
        "dbname", "host", "port", "user", "dbname", "password",
        "application_name", NULL,
    };
    const char *values[] = {
        options->connection_string, options->host, options->port,
        options->username, options->dbname, password, "migrapg", NULL,
    };

    return PQconnectdbParams(keywords, values, 1);
}

/** Open a connection and apply psql-compatible password prompting policy. */
PGconn *
migrapg_connection_open(
    const struct migrapg_connection_options *options,
    char error[MIGRAPG_CONNECTION_ERROR_SIZE]
)
{
    char password[MIGRAPG_PASSWORD_SIZE] = {0};
    PGconn *connection;
    int should_prompt = options->password_mode
        == MIGRAPG_CONNECTION_PASSWORD_PROMPT;

    error[0] = '\0';
    if (should_prompt && prompt_password(password, error) != 0) {
        clear_password(password, sizeof(password));
        return NULL;
    }

    connection = connect_once(options, should_prompt ? password : NULL);
    if (connection == NULL) {
        clear_password(password, sizeof(password));
        copy_error(error, "libpq could not allocate a connection");
        return NULL;
    }
    if (PQstatus(connection) != CONNECTION_OK
        && options->password_mode == MIGRAPG_CONNECTION_PASSWORD_DEFAULT
        && PQconnectionNeedsPassword(connection)) {
        PQfinish(connection);
        if (prompt_password(password, error) != 0) {
            clear_password(password, sizeof(password));
            return NULL;
        }
        connection = connect_once(options, password);
        should_prompt = 1;
        if (connection == NULL) {
            clear_password(password, sizeof(password));
            copy_error(error, "libpq could not allocate a connection");
            return NULL;
        }
    }
    if (should_prompt)
        clear_password(password, sizeof(password));
    if (PQstatus(connection) != CONNECTION_OK) {
        copy_error(error, PQerrorMessage(connection));
        PQfinish(connection);
        return NULL;
    }

    return connection;
}
