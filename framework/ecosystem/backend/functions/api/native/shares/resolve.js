import {now, json, fail, session} from "../../../_lib/native_security.mjs";
import {canonicalPair, sha256Hex} from "../../../_lib/native_social.mjs";
import {canResolveShare} from "../../../_lib/native_shares.mjs";

const STATUS = {
  share_not_found: 404,
  auth_required: 401,
  friend_required: 403,
  share_revoked: 410,
  share_expired: 410,
  share_exhausted: 410,
};

export async function onRequestGet({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);

  const url = new URL(request.url);
  const token = (url.searchParams.get("token") || "").trim();
  if (!token || token.length > 256) return fail("invalid_token", 400);

  try {
    const tokenHash = await sha256Hex(token);
    const ts = now();
    const share = await db.prepare(
      "SELECT share_id, owner_subject, target_type, payload_meta_json, audience, " +
      "expires_at, revoked_at, max_uses, uses_count FROM native_shares WHERE token_hash=?"
    ).bind(tokenHash).first();
    if (!share) return fail("share_not_found", 404);

    const hasAuth = Boolean(request.headers.get("authorization"));
    const viewer = hasAuth ? await session(request, {...env, POSTLAIN_ID_DB: db}) : null;
    let isFriend = false;
    if (share.audience === "friend" && viewer && viewer.user_id !== share.owner_subject) {
      const [a, b] = canonicalPair(share.owner_subject, viewer.user_id);
      const row = await db.prepare(
        "SELECT 1 AS ok FROM native_friendships WHERE subject_a=? AND subject_b=?"
      ).bind(a, b).first();
      isFriend = Boolean(row);
    }

    const check = canResolveShare(share, {
      viewerSubject: viewer?.user_id ?? null,
      isFriend,
      nowSec: ts,
    });
    if (!check.ok) return fail(check.error, STATUS[check.error] || 400);

    const updated = await db.prepare(
      "UPDATE native_shares SET uses_count=uses_count+1 " +
      "WHERE share_id=? AND revoked_at IS NULL AND expires_at>? AND uses_count<max_uses"
    ).bind(share.share_id, ts).run();
    if (updated.meta?.changes !== 1) return fail("share_exhausted", 410);

    let meta = {};
    try {
      meta = JSON.parse(share.payload_meta_json || "{}");
    } catch (_) {
      meta = {};
    }
    return json({
      share_id: share.share_id,
      target_type: share.target_type,
      audience: share.audience,
      meta,
      expires_at: share.expires_at,
      uses_count: share.uses_count + 1,
      max_uses: share.max_uses,
    });
  } catch (_) {
    return fail("shares_unavailable", 503);
  }
}
