test('help', migrapg, args : ['--help'])
test('version', migrapg, args : ['--version'])

test('parse execute defaults', migrapg, args : ['execute'])
test('parse execute path', migrapg, args : ['execute', 'migrations'])
test(
    'parse execute connection options',
    migrapg,
    args : [
        '-h', 'localhost',
        '-p', '5432',
        '-U', 'postgres',
        '-d', 'example',
        '-w',
        'execute',
    ],
)
test(
    'parse execute connection string',
    migrapg,
    args : ['--connection-string', 'dbname=example', 'execute'],
)
test('parse new defaults', migrapg, args : ['new', 'add_users'])
test('parse new path', migrapg, args : ['new', 'migrations', 'add_users'])

test('reject missing command', migrapg, should_fail : true)
test('reject unknown option', migrapg, args : ['--unknown'], should_fail : true)
test('reject unknown command', migrapg, args : ['unknown'], should_fail : true)
test('reject execute operands', migrapg, args : ['execute', 'one', 'two'], should_fail : true)
test('reject new without name', migrapg, args : ['new'], should_fail : true)
