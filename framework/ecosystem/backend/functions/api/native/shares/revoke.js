import {now, json, fail, body, session} from "../../../_lib/native_security.mjs";
import {canRevokeShare} from "../../../_lib/native_shares.mjs";

const STATUS = {
  share_not_found: 404,
  forbidden: 403,
};

export async function onRequestPost({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  let payload;
  try {
    payload = await body(request, 1024);
  } catch (_) {
    return fail("invalid_json", 400);
  }

  const shareId = typeof payload?.share_id === "string"
    ? payload.share_id.trim()
    : (typeof payload?.shareId === "string" ? payload.shareId.trim() : "");
  if (!shareId || shareId.length > 128) return fail("invalid_share_id", 400);

  try {
    const share = await db.prepare(
      "SELECT share_id, owner_subject, revoked_at FROM native_shares WHERE share_id=?"
    ).bind(shareId).first();
    const check = canRevokeShare(share, user.user_id);
    if (!check.ok) return fail(check.error, STATUS[check.error] || 400);

    const ts = now();
    await db.prepare(
      "UPDATE native_shares SET revoked_at=COALESCE(revoked_at, ?) WHERE share_id=? AND owner_subject=?"
    ).bind(ts, shareId, user.user_id).run();
    return json({ok: true, share_id: shareId, revoked_at: share.revoked_at ?? ts});
  } catch (_) {
    return fail("shares_unavailable", 503);
  }
}
