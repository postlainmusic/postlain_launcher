// PT-18 Adaptive Sharing: pure validation & capability checks for revocable friend/guest shares.

export const DEFAULT_SHARE_TTL_SEC = 24 * 60 * 60;
export const MAX_SHARE_TTL_SEC = 30 * 24 * 60 * 60;
export const MAX_SHARE_USES = 100;

export function buildSharePolicy(input, nowSec) {
  const audience = input?.audience === "friend" ? "friend" : "guest";
  const rawTtl = Number.isFinite(input?.ttlSec) ? Math.floor(input.ttlSec) : DEFAULT_SHARE_TTL_SEC;
  const ttlSec = Math.max(60, Math.min(MAX_SHARE_TTL_SEC, rawTtl));
  const rawUses = Number.isFinite(input?.maxUses) ? Math.floor(input.maxUses) : 1;
  const maxUses = Math.max(1, Math.min(MAX_SHARE_USES, rawUses));
  const targetType = typeof input?.targetType === "string" && input.targetType.length > 0
    ? input.targetType.slice(0, 64)
    : "link";
  const payloadMeta = JSON.stringify(input?.meta ?? {});
  if (payloadMeta.length > 4096) throw new Error("payload_meta_too_large");
  return {
    audience,
    target_type: targetType,
    payload_meta_json: payloadMeta,
    created_at: nowSec,
    expires_at: nowSec + ttlSec,
    max_uses: maxUses,
    uses_count: 0,
    revoked_at: null,
  };
}

export function canResolveShare(share, { viewerSubject, isFriend, nowSec }) {
  if (!share) return { ok: false, error: "share_not_found" };
  if (share.revoked_at != null) return { ok: false, error: "share_revoked" };
  if (share.expires_at <= nowSec) return { ok: false, error: "share_expired" };
  if (share.uses_count >= share.max_uses) return { ok: false, error: "share_exhausted" };
  if (share.audience === "friend") {
    if (!viewerSubject) return { ok: false, error: "auth_required" };
    if (viewerSubject !== share.owner_subject && !isFriend) {
      return { ok: false, error: "friend_required" };
    }
  }
  return { ok: true };
}

export function canRevokeShare(share, actorSubject) {
  if (!share) return { ok: false, error: "share_not_found" };
  if (!actorSubject || share.owner_subject !== actorSubject) {
    return { ok: false, error: "forbidden" };
  }
  return { ok: true };
}
