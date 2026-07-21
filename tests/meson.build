test('help', migrapg, args : ['--help'])
test('version', migrapg, args : ['--version'])

test('reject missing command', migrapg, should_fail : true)
test('reject unknown option', migrapg, args : ['--unknown'], should_fail : true)
test('reject unknown command', migrapg, args : ['unknown'], should_fail : true)
test('reject execute operands', migrapg, args : ['execute', 'one', 'two'], should_fail : true)
test('reject new without name', migrapg, args : ['new'], should_fail : true)

test(
    'option parsing',
    executable(
        'test_options',
        'test_options.c',
        dependencies : migrapg_dep,
    ),
)

test(
    'migration discovery',
    executable(
        'test_migrations',
        'test_migrations.c',
        dependencies : migrapg_dep,
    ),
)

test(
    'execution errors',
    executable(
        'test_execution_error',
        'test_execution_error.c',
        dependencies : migrapg_dep,
    ),
)

test(
    'CLI diagnostics',
    executable(
        'test_cli',
        'test_cli.c',
        dependencies : migrapg_dep,
    ),
)

# Database tests share the advisory-lock key and disposable migrapg schema.
test(
    'advisory lock',
    executable(
        'test_lock',
        'test_lock.c',
        dependencies : migrapg_dep,
    ),
    is_parallel : false,
)

test(
    'state initialization',
    executable(
        'test_state',
        'test_state.c',
        dependencies : migrapg_dep,
    ),
    is_parallel : false,
)

test(
    'migration reconciliation',
    executable(
        'test_reconcile',
        'test_reconcile.c',
        dependencies : migrapg_dep,
    ),
)

test(
    'migration transaction',
    executable(
        'test_executor',
        'test_executor.c',
        dependencies : migrapg_dep,
    ),
    is_parallel : false,
)

test(
    'CLI filesystem scenarios',
    import('python').find_installation('python3'),
    args : [
        files('test_cli.py'),
        migrapg,
    ],
)

test(
    'migration runner',
    import('python').find_installation('python3'),
    args : [
        files('test_runner.py'),
        migrapg,
        join_paths(meson.current_source_dir(), 'fixtures'),
    ],
    is_parallel : false,
)
