-- Native one-time device transfer. Tokens are stored only as hashes.
-- Apply only with the normal D1 migration/backup gate.
CREATE TABLE IF NOT EXISTS native_device_transfers (
 token_hash TEXT PRIMARY KEY NOT NULL,
 user_id TEXT NOT NULL REFERENCES users(id) ON DELETE CASCADE,
 platform TEXT NOT NULL CHECK(platform IN ('android','windows','macos','ios','linux')),
 from_device_hash TEXT NOT NULL CHECK(length(from_device_hash)=64),
 to_device_hash TEXT NOT NULL CHECK(length(to_device_hash)=64),
 created_at INTEGER NOT NULL,
 expires_at INTEGER NOT NULL,
 consumed_at INTEGER
);
CREATE INDEX IF NOT EXISTS idx_native_device_transfers_expiry
 ON native_device_transfers(expires_at);
CREATE INDEX IF NOT EXISTS idx_native_device_transfers_user_platform
 ON native_device_transfers(user_id,platform);
