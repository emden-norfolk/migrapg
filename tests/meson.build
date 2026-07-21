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

test(
    'database connection',
    executable(
        'test_connection',
        'test_connection.c',
        dependencies : connection_dep,
    ),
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
)

test(
    'state initialization',
    executable(
        'test_state',
        'test_state.c',
        dependencies : [connection_dep, lock_dep, state_dep],
    ),
)

test(
    'migration reconciliation',
    executable(
        'test_reconcile',
        'test_reconcile.c',
        dependencies : reconcile_dep,
    ),
)
