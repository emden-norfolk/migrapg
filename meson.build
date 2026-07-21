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

connection_lib = static_library(
    'connection',
    'src/connection.c',
    include_directories : src_inc,
    dependencies : libpq_dep,
)

connection_dep = declare_dependency(
    link_with : connection_lib,
    include_directories : src_inc,
    dependencies : libpq_dep,
)

execution_error_lib = static_library(
    'execution_error',
    'src/execution_error.c',
    include_directories : src_inc,
    dependencies : libpq_dep,
)

execution_error_dep = declare_dependency(
    link_with : execution_error_lib,
    include_directories : src_inc,
    dependencies : libpq_dep,
)

executor_lib = static_library(
    'executor',
    'src/executor.c',
    include_directories : src_inc,
    dependencies : [execution_error_dep, libpq_dep],
)

executor_dep = declare_dependency(
    link_with : executor_lib,
    include_directories : src_inc,
    dependencies : [execution_error_dep, libpq_dep],
)

lock_lib = static_library(
    'lock',
    'src/lock.c',
    include_directories : src_inc,
    dependencies : [execution_error_dep, libpq_dep],
)

lock_dep = declare_dependency(
    link_with : lock_lib,
    include_directories : src_inc,
    dependencies : [execution_error_dep, libpq_dep],
)

state_lib = static_library(
    'state',
    'src/state.c',
    include_directories : src_inc,
    dependencies : [execution_error_dep, libpq_dep],
)

state_dep = declare_dependency(
    link_with : state_lib,
    include_directories : src_inc,
    dependencies : [execution_error_dep, libpq_dep],
)

options_lib = static_library(
    'options',
    'src/options.c',
    include_directories : src_inc,
)

options_dep = declare_dependency(
    link_with : options_lib,
    include_directories : src_inc,
)

migrations_lib = static_library(
    'migrations',
    'src/migrations.c',
    include_directories : src_inc,
    dependencies : libcrypto_dep,
)

migrations_dep = declare_dependency(
    link_with : migrations_lib,
    include_directories : src_inc,
    dependencies : libcrypto_dep,
)

new_migration_lib = static_library(
    'new_migration',
    'src/new_migration.c',
    include_directories : src_inc,
)

new_migration_dep = declare_dependency(
    link_with : new_migration_lib,
    include_directories : src_inc,
)

reconcile_lib = static_library(
    'reconcile',
    'src/reconcile.c',
    include_directories : src_inc,
    dependencies : [execution_error_dep, migrations_dep, state_dep],
)

reconcile_dep = declare_dependency(
    link_with : reconcile_lib,
    include_directories : src_inc,
    dependencies : [execution_error_dep, migrations_dep, state_dep],
)

runner_lib = static_library(
    'runner',
    'src/runner.c',
    include_directories : src_inc,
    dependencies : [
        connection_dep,
        execution_error_dep,
        executor_dep,
        lock_dep,
        migrations_dep,
        reconcile_dep,
        state_dep,
    ],
)

runner_dep = declare_dependency(
    link_with : runner_lib,
    include_directories : src_inc,
    dependencies : [
        connection_dep,
        execution_error_dep,
        executor_dep,
        lock_dep,
        migrations_dep,
        reconcile_dep,
        state_dep,
    ],
)

cli_lib = static_library(
    'cli',
    'src/cli.c',
    include_directories : src_inc,
    dependencies : [execution_error_dep, runner_dep],
)

cli_dep = declare_dependency(
    link_with : cli_lib,
    include_directories : src_inc,
    dependencies : [execution_error_dep, runner_dep],
)

migrapg = executable(
    'migrapg',
    'src/main.c',
    include_directories : src_inc,
    dependencies : [
        cli_dep,
        connection_dep,
        execution_error_dep,
        executor_dep,
        lock_dep,
        migrations_dep,
        new_migration_dep,
        options_dep,
        reconcile_dep,
        runner_dep,
        state_dep,
    ],
    install : true,
)

subdir('tests')
