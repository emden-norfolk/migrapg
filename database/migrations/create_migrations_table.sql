CREATE TABLE migrations (
    filename text PRIMARY KEY
        CHECK (octet_length(filename) <= 255),
    checksum bytea NOT NULL
        CHECK (octet_length(checksum) = 32),
    applied_at timestamptz NOT NULL DEFAULT current_timestamp
);
