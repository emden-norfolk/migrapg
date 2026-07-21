#define _POSIX_C_SOURCE 200809L

#include "migrations.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CHECK(expression)                                                     \
    do {                                                                      \
        if (!(expression)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n",                    \
                __FILE__, __LINE__, #expression);                             \
            exit(EXIT_FAILURE);                                               \
        }                                                                     \
    } while (0)

/* A temporary directory isolates filesystem filtering and ordering behavior. */
static void
write_file(const char *directory, const char *filename, const char *contents)
{
    char path[512];
    const size_t size = strlen(contents);
    size_t offset = 0;
    int file;

    CHECK(snprintf(path, sizeof path, "%s/%s", directory, filename)
        < (int)sizeof path);
    file = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    CHECK(file != -1);
    while (offset < size) {
        const ssize_t amount = write(file, contents + offset, size - offset);

        CHECK(amount > 0);
        offset += (size_t)amount;
    }
    CHECK(close(file) == 0);
}

static void
remove_entry(const char *directory, const char *filename)
{
    char path[512];

    CHECK(snprintf(path, sizeof path, "%s/%s", directory, filename)
        < (int)sizeof path);
    CHECK(unlink(path) == 0);
}

static void
test_read_sort_and_checksum(void)
{
    static const unsigned char abc_sha256[MIGRAPG_CHECKSUM_SIZE] = {
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea,
        0x41, 0x41, 0x40, 0xde, 0x5d, 0xae, 0x22, 0x23,
        0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c,
        0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad,
    };
    char directory[] = "/tmp/migrapg-migrations-XXXXXX";
    char ignored_directory[512];
    char error[MIGRAPG_ERROR_SIZE];
    struct migrapg_migrations migrations;

    CHECK(mkdtemp(directory) != NULL);
    write_file(directory, "20260720_002_second.sql", "second");
    write_file(directory, "20260720_001_first.sql", "abc");
    write_file(directory, ".hidden.sql", "hidden");
    write_file(directory, "notes.txt", "notes");
    CHECK(snprintf(
        ignored_directory,
        sizeof ignored_directory,
        "%s/not_a_file.sql",
        directory
    ) < (int)sizeof ignored_directory);
    CHECK(mkdir(ignored_directory, 0700) == 0);

    CHECK(migrapg_migrations_read(directory, &migrations, error) == 0);
    CHECK(migrations.count == 2);
    CHECK(strcmp(migrations.items[0].filename, "20260720_001_first.sql") == 0);
    CHECK(strcmp(migrations.items[1].filename, "20260720_002_second.sql") == 0);
    CHECK(migrations.items[0].sql_size == 3);
    CHECK(strcmp(migrations.items[0].sql, "abc") == 0);
    CHECK(memcmp(
        migrations.items[0].checksum,
        abc_sha256,
        MIGRAPG_CHECKSUM_SIZE
    ) == 0);
    migrapg_migrations_free(&migrations);
    CHECK(migrations.items == NULL);
    CHECK(migrations.count == 0);

    remove_entry(directory, "20260720_002_second.sql");
    remove_entry(directory, "20260720_001_first.sql");
    remove_entry(directory, ".hidden.sql");
    remove_entry(directory, "notes.txt");
    CHECK(rmdir(ignored_directory) == 0);
    CHECK(rmdir(directory) == 0);
}

static void
test_missing_directory(void)
{
    char error[MIGRAPG_ERROR_SIZE];
    struct migrapg_migrations migrations;

    errno = 0;
    CHECK(migrapg_migrations_read(
        "/tmp/migrapg-directory-that-does-not-exist",
        &migrations,
        error
    ) == -1);
    CHECK(strstr(error, "cannot open migrations directory") != NULL);
    CHECK(migrations.items == NULL);
    CHECK(migrations.count == 0);
}

int
main(void)
{
    test_read_sort_and_checksum();
    test_missing_directory();
    return EXIT_SUCCESS;
}
