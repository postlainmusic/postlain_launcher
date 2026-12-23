-- Native Social: one-use friend codes, bilateral friendships, short-TTL presence, game invites.
-- Source-only migration; do not apply to production without separate owner approval.

CREATE TABLE IF NOT EXISTS native_friend_codes (
  code_hash TEXT PRIMARY KEY,
  issuer_subject TEXT NOT NULL,
  created_at INTEGER NOT NULL,
  expires_at INTEGER NOT NULL,
  used_by_subject TEXT,
  used_at INTEGER
);
CREATE INDEX IF NOT EXISTS idx_native_friend_codes_issuer ON native_friend_codes(issuer_subject);

CREATE TABLE IF NOT EXISTS native_friendships (
  subject_a TEXT NOT NULL,
  subject_b TEXT NOT NULL,
  created_at INTEGER NOT NULL,
  PRIMARY KEY (subject_a, subject_b),
  CHECK (subject_a < subject_b)
);
CREATE INDEX IF NOT EXISTS idx_native_friendships_b ON native_friendships(subject_b);

CREATE TABLE IF NOT EXISTS native_presence (
  subject TEXT PRIMARY KEY,
  status TEXT NOT NULL,
  game_id TEXT,
  game_title TEXT,
  updated_at INTEGER NOT NULL,
  expires_at INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS native_game_invites (
  invite_id TEXT PRIMARY KEY,
  from_subject TEXT NOT NULL,
  to_subject TEXT NOT NULL,
  game_id TEXT NOT NULL,
  game_title TEXT NOT NULL,
  created_at INTEGER NOT NULL,
  expires_at INTEGER NOT NULL,
  status TEXT NOT NULL DEFAULT 'pending'
);
CREATE INDEX IF NOT EXISTS idx_native_game_invites_to ON native_game_invites(to_subject, expires_at);
