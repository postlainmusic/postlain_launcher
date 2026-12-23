// PT-17 Continuity LAN-first pairing signaling helpers.

export const CONTINUITY_PAIR_TTL_SEC = 10 * 60;

export function sanitizeLanHint(hint) {
  if (!hint || typeof hint !== "object") return null;
  const host = typeof hint.host === "string" ? hint.host.slice(0, 64) : "";
  const port = Number.isInteger(hint.port) && hint.port > 0 && hint.port <= 65535 ? hint.port : 0;
  if (!host || !port) return null;
  const proto = hint.proto === "tcp" ? "tcp" : "udp";
  return { host, port, proto };
}

export function canAcceptPair(pair, { ownerSubject, peerDeviceId, nowSec }) {
  if (!pair) return { ok: false, error: "pair_not_found" };
  if (pair.state === "revoked" || pair.revoked_at != null) return { ok: false, error: "pair_revoked" };
  if (pair.state !== "pending") return { ok: false, error: "pair_not_pending" };
  if (pair.expires_at <= nowSec) return { ok: false, error: "pair_expired" };
  if (!ownerSubject || pair.owner_subject !== ownerSubject) return { ok: false, error: "forbidden" };
  if (!peerDeviceId || peerDeviceId === pair.initiator_device_id) return { ok: false, error: "invalid_peer_device" };
  return { ok: true };
}

export function canRevokePair(pair, ownerSubject) {
  if (!pair) return { ok: false, error: "pair_not_found" };
  if (!ownerSubject || pair.owner_subject !== ownerSubject) return { ok: false, error: "forbidden" };
  return { ok: true };
}
