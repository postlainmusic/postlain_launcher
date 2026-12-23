import {now, json, fail, body, session} from "../../../../_lib/native_security.mjs";
import {sha256Hex, validateCodeRedemption} from "../../../../_lib/native_social.mjs";

const STATUS = {
  code_not_found: 404,
  code_already_used: 409,
  code_expired: 410,
  cannot_add_self: 400,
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

  const rawCode = typeof payload?.code === "string" ? payload.code.trim().toUpperCase() : "";
  if (!/^[A-Z0-9]{6,32}$/.test(rawCode)) return fail("invalid_code", 400);

  try {
    const codeHash = await sha256Hex(rawCode);
    const ts = now();
    const row = await db.prepare(
      "SELECT code_hash, issuer_subject, expires_at, used_at FROM native_friend_codes WHERE code_hash=?"
    ).bind(codeHash).first();
    const check = validateCodeRedemption(row, user.user_id, ts);
    if (!check.ok) return fail(check.error, STATUS[check.error] || 400);

    const consumed = await db.prepare(
      "UPDATE native_friend_codes SET used_by_subject=?, used_at=? WHERE code_hash=? AND used_at IS NULL AND expires_at>?"
    ).bind(user.user_id, ts, codeHash, ts).run();
    if (consumed.meta?.changes !== 1) return fail("code_already_used", 409);

    await db.prepare(
      "INSERT OR IGNORE INTO native_friendships(subject_a, subject_b, created_at) VALUES(?, ?, ?)"
    ).bind(check.pair[0], check.pair[1], ts).run();
    return json({ok: true, friend_subject: row.issuer_subject});
  } catch (_) {
    return fail("social_unavailable", 503);
  }
}
