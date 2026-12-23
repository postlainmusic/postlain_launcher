-- PT-18 Adaptive Sharing: revocable hashed friend/guest share capabilities.
-- Source-only migration; do not apply to production without separate owner approval.

CREATE TABLE IF NOT EXISTS native_shares (
  share_id TEXT PRIMARY KEY,
  token_hash TEXT NOT NULL UNIQUE,
  owner_subject TEXT NOT NULL,
  target_type TEXT NOT NULL,
  payload_meta_json TEXT NOT NULL,
  audience TEXT NOT NULL CHECK (audience IN ('friend', 'guest')),
  created_at INTEGER NOT NULL,
  expires_at INTEGER NOT NULL,
  revoked_at INTEGER,
  max_uses INTEGER NOT NULL DEFAULT 1,
  uses_count INTEGER NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS idx_native_shares_owner ON native_shares(owner_subject, created_at DESC);
