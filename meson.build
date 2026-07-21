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

migrapg = executable(
    'migrapg',
    'src/main.c',
    include_directories : src_inc,
    dependencies : [connection_dep, migrations_dep, options_dep],
    install : true,
)

subdir('tests')
