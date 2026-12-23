import {now, json, fail, session} from "../../../../_lib/native_security.mjs";
import {FRIEND_CODE_TTL_SEC, randomCode, sha256Hex} from "../../../../_lib/native_social.mjs";

export async function onRequestPost({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  try {
    const code = randomCode(6);
    const codeHash = await sha256Hex(code);
    const ts = now();
    const expiresAt = ts + FRIEND_CODE_TTL_SEC;
    await db.prepare(
      "INSERT INTO native_friend_codes(code_hash, issuer_subject, created_at, expires_at) VALUES(?, ?, ?, ?)"
    ).bind(codeHash, user.user_id, ts, expiresAt).run();
    return json({code, expires_at: expiresAt}, 201);
  } catch (_) {
    return fail("social_unavailable", 503);
  }
}
