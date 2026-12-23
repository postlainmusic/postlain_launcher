import {now, json, fail, session} from "../../../_lib/native_security.mjs";

export async function onRequestGet({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  try {
    const ts = now();
    const result = await db.prepare(
      "SELECT " +
      "CASE WHEN f.subject_a=? THEN f.subject_b ELSE f.subject_a END AS subject, " +
      "f.created_at, p.status, p.game_id, p.game_title, p.updated_at, p.expires_at " +
      "FROM native_friendships f " +
      "LEFT JOIN native_presence p " +
      "ON p.subject=(CASE WHEN f.subject_a=? THEN f.subject_b ELSE f.subject_a END) AND p.expires_at>? " +
      "WHERE f.subject_a=? OR f.subject_b=? " +
      "ORDER BY f.created_at DESC"
    ).bind(user.user_id, user.user_id, ts, user.user_id, user.user_id).all();
    return json({friends: result?.results ?? []});
  } catch (_) {
    return fail("social_unavailable", 503);
  }
}
