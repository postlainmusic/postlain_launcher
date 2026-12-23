// Pure testable helpers for Native Social (one-use friend codes, friendships, presence, invites).
// Authentication and D1 bindings are injected by route handlers.

export const FRIEND_CODE_TTL_SEC = 15 * 60;
export const PRESENCE_TTL_SEC = 5 * 60;
export const INVITE_TTL_SEC = 10 * 60;

export function canonicalPair(a, b) {
  if (!a || !b || a === b) throw new Error("invalid_friendship_pair");
  return a < b ? [a, b] : [b, a];
}

export async function sha256Hex(value) {
  const bytes = new TextEncoder().encode(String(value));
  const digest = await crypto.subtle.digest("SHA-256", bytes);
  return [...new Uint8Array(digest)].map((x) => x.toString(16).padStart(2, "0")).join("");
}

export function randomCode(bytes = 6) {
  const buf = new Uint8Array(bytes);
  crypto.getRandomValues(buf);
  return [...buf].map((x) => x.toString(16).padStart(2, "0")).join("").toUpperCase();
}

export function validateCodeRedemption(row, redeemerSubject, nowSec) {
  if (!row) return { ok: false, error: "code_not_found" };
  if (row.used_at != null) return { ok: false, error: "code_already_used" };
  if (row.expires_at <= nowSec) return { ok: false, error: "code_expired" };
  if (row.issuer_subject === redeemerSubject) return { ok: false, error: "cannot_add_self" };
  return { ok: true, pair: canonicalPair(row.issuer_subject, redeemerSubject) };
}

export function normalizePresence(input, nowSec) {
  const allowed = new Set(["online", "playing", "away", "offline"]);
  const status = allowed.has(input?.status) ? input.status : "online";
  const gameId = typeof input?.gameId === "string" ? input.gameId.slice(0, 128) : null;
  const gameTitle = typeof input?.gameTitle === "string" ? input.gameTitle.slice(0, 128) : null;
  return {
    status,
    game_id: status === "playing" ? gameId : null,
    game_title: status === "playing" ? gameTitle : null,
    updated_at: nowSec,
    expires_at: nowSec + PRESENCE_TTL_SEC,
  };
}
