CREATE TABLE migrapg_runner_rollback_test (
    value integer NOT NULL
);

INSERT INTO migrapg_runner_rollback_test (value) VALUES (42);
SELECT 1 / 0;
