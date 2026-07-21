project(
    'migrapg',
    'c',
    version : '0.1.0',
    default_options : [
        'c_std=c11',
        'warning_level=3',
        'werror=true',
    ],
)

add_project_arguments(
    '-Wpedantic',
    '-Wjump-misses-init',
    '-Wmissing-field-initializers',
    language : 'c',
)

libcrypto_dep = dependency('libcrypto')
libpq_dep = dependency('libpq')
src_inc = include_directories('src')

migrapg_lib = static_library(
    'migrapg_internal',
    files(
        'src/cli.c',
        'src/connection.c',
        'src/execution_error.c',
        'src/executor.c',
        'src/lock.c',
        'src/migrations.c',
        'src/new_migration.c',
        'src/options.c',
        'src/reconcile.c',
        'src/runner.c',
        'src/state.c',
    ),
    include_directories : src_inc,
    dependencies : [libcrypto_dep, libpq_dep],
)

migrapg_dep = declare_dependency(
    link_with : migrapg_lib,
    include_directories : src_inc,
    dependencies : [libcrypto_dep, libpq_dep],
)

migrapg = executable(
    'migrapg',
    'src/main.c',
    dependencies : migrapg_dep,
    install : true,
)

subdir('tests')
