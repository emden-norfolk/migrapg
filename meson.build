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

migrapg = executable(
    'migrapg',
    'src/main.c',
    'src/options.c',
    include_directories : include_directories('src'),
    install : true,
)

subdir('tests')
