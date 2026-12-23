import {json, fail, session} from "../../../_lib/native_security.mjs";

export async function onRequestGet({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  try {
    const result = await db.prepare(
      "SELECT share_id, target_type, payload_meta_json, audience, created_at, expires_at, revoked_at, max_uses, uses_count " +
      "FROM native_shares WHERE owner_subject=? ORDER BY created_at DESC LIMIT 100"
    ).bind(user.user_id).all();
    return json({shares: result?.results ?? []});
  } catch (_) {
    return fail("shares_unavailable", 503);
  }
}
