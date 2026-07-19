#ifndef MIGRAPG_MIGRATIONS_H
#define MIGRAPG_MIGRATIONS_H

#include <stddef.h>

#define MIGRAPG_CHECKSUM_SIZE 32
#define MIGRAPG_ERROR_SIZE 512

struct migrapg_migration {
    char *filename;
    char *sql;
    size_t sql_size;
    unsigned char checksum[MIGRAPG_CHECKSUM_SIZE];
};

struct migrapg_migrations {
    struct migrapg_migration *items;
    size_t count;
};

int migrapg_migrations_read(
    const char *path,
    struct migrapg_migrations *migrations,
    char error[MIGRAPG_ERROR_SIZE]
);
void migrapg_migrations_free(struct migrapg_migrations *migrations);

#endif
