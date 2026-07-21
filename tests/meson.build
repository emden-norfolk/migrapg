test('help', migrapg, args : ['--help'])
test('version', migrapg, args : ['--version'])

test('parse new defaults', migrapg, args : ['new', 'add_users'])
test('parse new path', migrapg, args : ['new', 'migrations', 'add_users'])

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
        dependencies : options_dep,
    ),
)

test(
    'migration discovery',
    executable(
        'test_migrations',
        'test_migrations.c',
        dependencies : migrations_dep,
    ),
)

# Database tests share the advisory-lock key and disposable migrapg schema.
test(
    'database connection',
    executable(
        'test_connection',
        'test_connection.c',
        dependencies : connection_dep,
    ),
    is_parallel : false,
)

test(
    'execution errors',
    executable(
        'test_execution_error',
        'test_execution_error.c',
        dependencies : execution_error_dep,
    ),
)

test(
    'advisory lock',
    executable(
        'test_lock',
        'test_lock.c',
        dependencies : [connection_dep, lock_dep],
    ),
    is_parallel : false,
)

test(
    'state initialization',
    executable(
        'test_state',
        'test_state.c',
        dependencies : [connection_dep, lock_dep, state_dep],
    ),
    is_parallel : false,
)

test(
    'migration reconciliation',
    executable(
        'test_reconcile',
        'test_reconcile.c',
        dependencies : reconcile_dep,
    ),
)

test(
    'migration transaction',
    executable(
        'test_executor',
        'test_executor.c',
        dependencies : [connection_dep, executor_dep, lock_dep, state_dep],
    ),
    is_parallel : false,
)

test(
    'migration runner',
    executable(
        'test_runner',
        'test_runner.c',
        dependencies : [connection_dep, lock_dep, runner_dep],
    ),
    args : [join_paths(meson.current_source_dir(), 'fixtures'), migrapg],
    is_parallel : false,
)
