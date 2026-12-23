import {now, json, fail, body, session} from "../../../_lib/native_security.mjs";
import {normalizePresence} from "../../../_lib/native_social.mjs";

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

  try {
    const presence = normalizePresence(payload, now());
    await db.prepare(
      "INSERT INTO native_presence(subject, status, game_id, game_title, updated_at, expires_at) " +
      "VALUES(?, ?, ?, ?, ?, ?) " +
      "ON CONFLICT(subject) DO UPDATE SET " +
      "status=excluded.status, game_id=excluded.game_id, game_title=excluded.game_title, " +
      "updated_at=excluded.updated_at, expires_at=excluded.expires_at"
    ).bind(
      user.user_id,
      presence.status,
      presence.game_id,
      presence.game_title,
      presence.updated_at,
      presence.expires_at,
    ).run();
    return json({ok: true, presence});
  } catch (_) {
    return fail("social_unavailable", 503);
  }
}
