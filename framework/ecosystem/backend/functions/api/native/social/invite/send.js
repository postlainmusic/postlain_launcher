import {now, json, fail, body, session} from "../../../../_lib/native_security.mjs";
import {INVITE_TTL_SEC, canonicalPair} from "../../../../_lib/native_social.mjs";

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

  const toSubject = typeof payload?.to_subject === "string"
    ? payload.to_subject.trim()
    : (typeof payload?.toSubject === "string" ? payload.toSubject.trim() : "");
  const gameId = typeof payload?.game_id === "string"
    ? payload.game_id.trim().slice(0, 128)
    : (typeof payload?.gameId === "string" ? payload.gameId.trim().slice(0, 128) : "");
  const gameTitle = typeof payload?.game_title === "string"
    ? payload.game_title.trim().slice(0, 128)
    : (typeof payload?.gameTitle === "string" ? payload.gameTitle.trim().slice(0, 128) : "");

  if (!toSubject || toSubject === user.user_id || !gameId || !gameTitle) {
    return fail("invalid_invite", 400);
  }

  try {
    const [a, b] = canonicalPair(user.user_id, toSubject);
    const friendship = await db.prepare(
      "SELECT 1 AS ok FROM native_friendships WHERE subject_a=? AND subject_b=?"
    ).bind(a, b).first();
    if (!friendship) return fail("not_friends", 403);

    const inviteId = crypto.randomUUID();
    const ts = now();
    const expiresAt = ts + INVITE_TTL_SEC;
    await db.prepare(
      "INSERT INTO native_game_invites(invite_id, from_subject, to_subject, game_id, game_title, created_at, expires_at, status) " +
      "VALUES(?, ?, ?, ?, ?, ?, ?, 'pending')"
    ).bind(inviteId, user.user_id, toSubject, gameId, gameTitle, ts, expiresAt).run();
    return json({invite_id: inviteId, expires_at: expiresAt, status: "pending"}, 201);
  } catch (_) {
    return fail("social_unavailable", 503);
  }
}
