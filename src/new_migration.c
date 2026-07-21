#define _POSIX_C_SOURCE 200809L

#include "new_migration.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/** Retain a concise filesystem or validation failure for the CLI. */
static void
set_error(char error[MIGRAPG_NEW_ERROR_SIZE], const char *format, ...)
{
    va_list arguments;

    va_start(arguments, format);
    (void)vsnprintf(error, MIGRAPG_NEW_ERROR_SIZE, format, arguments);
    va_end(arguments);
}

/** Accept names that remain readable and cannot introduce path components. */
static int
valid_name(const char *name)
{
    const unsigned char *character = (const unsigned char *)name;
    size_t length = 0;

    while (*character != '\0') {
        if (!isalnum(*character) && *character != '_' && *character != '-')
            return 0;
        ++character;
        ++length;
    }
    return length > 0 && length <= 238;
}

/** Return the sequence from a regular migration matching today's prefix. */
static unsigned int
existing_sequence(DIR *directory, const char *date, const struct dirent *entry)
{
    struct stat status;
    const char *filename = entry->d_name;

    if (strncmp(filename, date, 8) != 0
        || filename[8] != '_'
        || !isdigit((unsigned char)filename[9])
        || !isdigit((unsigned char)filename[10])
        || !isdigit((unsigned char)filename[11])
        || filename[12] != '_')
        return 0;
    if (fstatat(
            dirfd(directory),
            filename,
            &status,
            AT_SYMLINK_NOFOLLOW
        ) != 0
        || !S_ISREG(status.st_mode))
        return 0;
    return (unsigned int)(filename[9] - '0') * 100
        + (unsigned int)(filename[10] - '0') * 10
        + (unsigned int)(filename[11] - '0');
}

/** Create the next migration atomically so concurrent creators cannot overwrite. */
int
migrapg_new_migration(
    const char *directory,
    const char *name,
    char created_path[MIGRAPG_NEW_PATH_SIZE],
    char error[MIGRAPG_NEW_ERROR_SIZE]
)
{
    char date[9];
    char filename[256];
    struct dirent *entry;
    struct tm local_time;
    time_t now;
    DIR *stream;
    unsigned int sequence = 0;
    int file = -1;

    created_path[0] = '\0';
    error[0] = '\0';
    if (!valid_name(name)) {
        set_error(error, "migration name must use only letters, digits, '_' or '-'");
        return -1;
    }
    now = time(NULL);
    if (now == (time_t)-1
        || localtime_r(&now, &local_time) == NULL
        || strftime(date, sizeof date, "%Y%m%d", &local_time) != 8) {
        set_error(error, "cannot determine the current date");
        return -1;
    }
    stream = opendir(directory);
    if (stream == NULL) {
        set_error(error, "cannot open migrations directory '%s': %s", directory, strerror(errno));
        return -1;
    }

    errno = 0;
    while ((entry = readdir(stream)) != NULL) {
        const unsigned int found = existing_sequence(stream, date, entry);

        if (found > sequence)
            sequence = found;
        errno = 0;
    }
    if (errno != 0) {
        set_error(error, "cannot read migrations directory '%s': %s", directory, strerror(errno));
        (void)closedir(stream);
        return -1;
    }

    while (sequence < 999) {
        ++sequence;
        if (snprintf(filename, sizeof filename, "%s_%03u_%s.sql", date, sequence, name)
            >= (int)sizeof filename
            || snprintf(created_path, MIGRAPG_NEW_PATH_SIZE, "%s/%s", directory, filename)
                >= MIGRAPG_NEW_PATH_SIZE) {
            set_error(error, "migration path is too long");
            (void)closedir(stream);
            created_path[0] = '\0';
            return -1;
        }
        file = openat(
            dirfd(stream),
            filename,
            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW,
            0666
        );
        if (file != -1)
            break;
        if (errno != EEXIST) {
            set_error(error, "cannot create migration '%s': %s", created_path, strerror(errno));
            (void)closedir(stream);
            created_path[0] = '\0';
            return -1;
        }
    }
    if (file == -1) {
        set_error(error, "no migration sequence remains for %s", date);
        (void)closedir(stream);
        created_path[0] = '\0';
        return -1;
    }
    if (close(file) != 0) {
        set_error(error, "cannot close migration '%s': %s", created_path, strerror(errno));
        (void)closedir(stream);
        return -1;
    }
    if (closedir(stream) != 0) {
        set_error(error, "cannot close migrations directory '%s': %s", directory, strerror(errno));
        return -1;
    }
    return 0;
}
