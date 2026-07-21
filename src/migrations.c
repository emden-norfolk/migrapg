#define _POSIX_C_SOURCE 200809L

#include "migrations.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <openssl/evp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Discovery owns complete SQL buffers and checksums in bytewise filename order. */
static void
set_error(char error[MIGRAPG_ERROR_SIZE], const char *format, ...)
{
    va_list arguments;

    va_start(arguments, format);
    (void)vsnprintf(error, MIGRAPG_ERROR_SIZE, format, arguments);
    va_end(arguments);
}

static int
has_sql_suffix(const char *filename)
{
    const size_t length = strlen(filename);

    return length > 4 && strcmp(filename + length - 4, ".sql") == 0;
}

static int
migration_compare(const void *left, const void *right)
{
    const struct migrapg_migration *left_migration = left;
    const struct migrapg_migration *right_migration = right;

    return strcmp(left_migration->filename, right_migration->filename);
}

void
migrapg_migrations_free(struct migrapg_migrations *migrations)
{
    size_t index;

    for (index = 0; index < migrations->count; ++index) {
        free(migrations->items[index].filename);
        free(migrations->items[index].sql);
    }
    free(migrations->items);
    *migrations = (struct migrapg_migrations) {0};
}

static int
append_filename(
    struct migrapg_migrations *migrations,
    size_t *capacity,
    const char *filename,
    char error[MIGRAPG_ERROR_SIZE]
)
{
    char *copy;

    if (migrations->count == *capacity) {
        const size_t new_capacity = *capacity == 0 ? 8 : *capacity * 2;
        struct migrapg_migration *items;

        if (new_capacity < *capacity
            || new_capacity > SIZE_MAX / sizeof *items) {
            set_error(error, "too many migration files");
            return -1;
        }
        items = realloc(migrations->items, new_capacity * sizeof *items);
        if (items == NULL) {
            set_error(error, "cannot allocate migration list: %s", strerror(errno));
            return -1;
        }
        migrations->items = items;
        *capacity = new_capacity;
    }

    copy = strdup(filename);
    if (copy == NULL) {
        set_error(error, "cannot allocate migration filename: %s", strerror(errno));
        return -1;
    }
    migrations->items[migrations->count] = (struct migrapg_migration) {
        .filename = copy,
    };
    ++migrations->count;
    return 0;
}

static int
read_migration(
    int directory_fd,
    struct migrapg_migration *migration,
    char error[MIGRAPG_ERROR_SIZE]
)
{
    struct stat status;
    char *sql;
    size_t offset = 0;
    int file_fd;
    unsigned int checksum_size = 0;

    file_fd = openat(
        directory_fd,
        migration->filename,
        O_RDONLY | O_CLOEXEC | O_NOFOLLOW
    );
    if (file_fd == -1) {
        set_error(
            error,
            "cannot open migration '%s': %s",
            migration->filename,
            strerror(errno)
        );
        return -1;
    }
    if (fstat(file_fd, &status) == -1) {
        set_error(
            error,
            "cannot inspect migration '%s': %s",
            migration->filename,
            strerror(errno)
        );
        (void)close(file_fd);
        return -1;
    }
    if (!S_ISREG(status.st_mode)) {
        set_error(error, "migration '%s' is not a regular file", migration->filename);
        (void)close(file_fd);
        return -1;
    }
    if (status.st_size < 0 || (uintmax_t)status.st_size > SIZE_MAX - 1) {
        set_error(error, "migration '%s' is too large", migration->filename);
        (void)close(file_fd);
        return -1;
    }

    migration->sql_size = (size_t)status.st_size;
    sql = malloc(migration->sql_size + 1);
    if (sql == NULL) {
        set_error(
            error,
            "cannot allocate migration '%s': %s",
            migration->filename,
            strerror(errno)
        );
        (void)close(file_fd);
        return -1;
    }

    while (offset < migration->sql_size) {
        const ssize_t amount =
            read(file_fd, sql + offset, migration->sql_size - offset);

        if (amount == -1 && errno == EINTR)
            continue;
        if (amount <= 0) {
            set_error(
                error,
                "cannot read migration '%s': %s",
                migration->filename,
                amount == 0 ? "file changed while reading" : strerror(errno)
            );
            free(sql);
            (void)close(file_fd);
            return -1;
        }
        offset += (size_t)amount;
    }
    if (close(file_fd) == -1) {
        set_error(
            error,
            "cannot close migration '%s': %s",
            migration->filename,
            strerror(errno)
        );
        free(sql);
        return -1;
    }
    if (memchr(sql, '\0', migration->sql_size) != NULL) {
        set_error(error, "migration '%s' contains a null byte", migration->filename);
        free(sql);
        return -1;
    }

    sql[migration->sql_size] = '\0';
    if (EVP_Digest(
            sql,
            migration->sql_size,
            migration->checksum,
            &checksum_size,
            EVP_sha256(),
            NULL
        ) != 1
        || checksum_size != MIGRAPG_CHECKSUM_SIZE) {
        set_error(error, "cannot checksum migration '%s'", migration->filename);
        free(sql);
        return -1;
    }

    migration->sql = sql;
    return 0;
}

int
migrapg_migrations_read(
    const char *path,
    struct migrapg_migrations *migrations,
    char error[MIGRAPG_ERROR_SIZE]
)
{
    struct dirent *entry;
    DIR *directory;
    size_t capacity = 0;
    size_t index;

    *migrations = (struct migrapg_migrations) {0};
    error[0] = '\0';
    directory = opendir(path);
    if (directory == NULL) {
        set_error(error, "cannot open migrations directory '%s': %s", path, strerror(errno));
        return -1;
    }

    for (;;) {
        struct stat status;

        errno = 0;
        entry = readdir(directory);
        if (entry == NULL)
            break;
        if (entry->d_name[0] == '.' || !has_sql_suffix(entry->d_name))
            continue;
        if (fstatat(
                dirfd(directory),
                entry->d_name,
                &status,
                AT_SYMLINK_NOFOLLOW
            ) == -1) {
            set_error(
                error,
                "cannot inspect migration '%s': %s",
                entry->d_name,
                strerror(errno)
            );
            goto fail;
        }
        if (S_ISREG(status.st_mode)
            && append_filename(migrations, &capacity, entry->d_name, error) != 0)
            goto fail;
    }
    if (errno != 0) {
        set_error(error, "cannot read migrations directory '%s': %s", path, strerror(errno));
        goto fail;
    }

    if (migrations->count > 1) {
        qsort(
            migrations->items,
            migrations->count,
            sizeof *migrations->items,
            migration_compare
        );
    }
    for (index = 0; index < migrations->count; ++index) {
        if (read_migration(dirfd(directory), &migrations->items[index], error) != 0)
            goto fail;
    }
    if (closedir(directory) == -1) {
        set_error(error, "cannot close migrations directory '%s': %s", path, strerror(errno));
        migrapg_migrations_free(migrations);
        return -1;
    }
    return 0;

fail:
    (void)closedir(directory);
    migrapg_migrations_free(migrations);
    return -1;
}
