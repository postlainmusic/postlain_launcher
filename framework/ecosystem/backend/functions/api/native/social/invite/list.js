import {now, json, fail, session} from "../../../../_lib/native_security.mjs";

export async function onRequestGet({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  try {
    const ts = now();
    const result = await db.prepare(
      "SELECT invite_id, from_subject, to_subject, game_id, game_title, created_at, expires_at, status " +
      "FROM native_game_invites " +
      "WHERE to_subject=? AND expires_at>? AND status='pending' " +
      "ORDER BY created_at DESC LIMIT 50"
    ).bind(user.user_id, ts).all();
    return json({invites: result?.results ?? []});
  } catch (_) {
    return fail("social_unavailable", 503);
  }
}
