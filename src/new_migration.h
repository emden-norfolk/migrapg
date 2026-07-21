#ifndef MIGRAPG_NEW_MIGRATION_H
#define MIGRAPG_NEW_MIGRATION_H

#define MIGRAPG_NEW_PATH_SIZE 4096
#define MIGRAPG_NEW_ERROR_SIZE 512

/** Create today's next numbered empty SQL migration in an existing directory. */
int migrapg_new_migration(
    const char *directory,
    const char *name,
    char created_path[MIGRAPG_NEW_PATH_SIZE],
    char error[MIGRAPG_NEW_ERROR_SIZE]
);

#endif
