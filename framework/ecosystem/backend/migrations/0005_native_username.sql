-- Native identity usernames are globally unique case-insensitively.
-- Apply through the normal reviewed migration path; source alone does not mutate production.
CREATE UNIQUE INDEX IF NOT EXISTS idx_users_username_ci
ON users(lower(username)) WHERE username IS NOT NULL;
