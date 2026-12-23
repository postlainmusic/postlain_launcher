-- PT-17 Continuity pairing signaling (LAN-first Android <-> Windows).
-- Source-only migration; do not apply to production without separate owner approval.

CREATE TABLE IF NOT EXISTS native_continuity_pairs (
  pair_id TEXT PRIMARY KEY,
  code_hash TEXT NOT NULL UNIQUE,
  owner_subject TEXT NOT NULL,
  initiator_device_id TEXT NOT NULL,
  peer_device_id TEXT,
  lan_hint_json TEXT,
  state TEXT NOT NULL CHECK (state IN ('pending', 'active', 'revoked')),
  created_at INTEGER NOT NULL,
  expires_at INTEGER NOT NULL,
  revoked_at INTEGER
);
CREATE INDEX IF NOT EXISTS idx_native_continuity_owner ON native_continuity_pairs(owner_subject, state);
