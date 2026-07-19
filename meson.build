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
src_inc = include_directories('src')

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
    'src/options.c',
    include_directories : src_inc,
    dependencies : migrations_dep,
    install : true,
)

subdir('tests')
