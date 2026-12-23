import {now, json, fail, body, session} from "../../../../_lib/native_security.mjs";
import {canRevokePair} from "../../../../_lib/native_continuity.mjs";

const STATUS = {
  pair_not_found: 404,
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

  const pairId = typeof payload?.pair_id === "string"
    ? payload.pair_id.trim()
    : (typeof payload?.pairId === "string" ? payload.pairId.trim() : "");
  if (!pairId || pairId.length > 128) return fail("invalid_pair_id", 400);

  try {
    const pair = await db.prepare(
      "SELECT pair_id, owner_subject, revoked_at FROM native_continuity_pairs WHERE pair_id=?"
    ).bind(pairId).first();
    const check = canRevokePair(pair, user.user_id);
    if (!check.ok) return fail(check.error, STATUS[check.error] || 400);

    const ts = now();
    await db.prepare(
      "UPDATE native_continuity_pairs SET state='revoked', revoked_at=COALESCE(revoked_at, ?) " +
      "WHERE pair_id=? AND owner_subject=?"
    ).bind(ts, pairId, user.user_id).run();
    return json({ok: true, pair_id: pairId, state: "revoked", revoked_at: pair.revoked_at ?? ts});
  } catch (_) {
    return fail("continuity_unavailable", 503);
  }
}
