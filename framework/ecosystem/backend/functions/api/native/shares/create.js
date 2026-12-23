import {now, json, fail, body, random, session} from "../../../_lib/native_security.mjs";
import {sha256Hex} from "../../../_lib/native_social.mjs";
import {buildSharePolicy} from "../../../_lib/native_shares.mjs";

export async function onRequestPost({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  let payload;
  try {
    payload = await body(request, 8192);
  } catch (_) {
    return fail("invalid_json", 400);
  }

  let policy;
  try {
    policy = buildSharePolicy(payload, now());
  } catch (err) {
    return fail(err?.message === "payload_meta_too_large" ? "payload_meta_too_large" : "invalid_share", 400);
  }

  try {
    const shareId = crypto.randomUUID();
    const token = random();
    const tokenHash = await sha256Hex(token);
    await db.prepare(
      "INSERT INTO native_shares(" +
      "share_id, token_hash, owner_subject, target_type, payload_meta_json, " +
      "audience, created_at, expires_at, revoked_at, max_uses, uses_count" +
      ") VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    ).bind(
      shareId,
      tokenHash,
      user.user_id,
      policy.target_type,
      policy.payload_meta_json,
      policy.audience,
      policy.created_at,
      policy.expires_at,
      policy.revoked_at,
      policy.max_uses,
      policy.uses_count,
    ).run();
    return json({
      share_id: shareId,
      token,
      audience: policy.audience,
      target_type: policy.target_type,
      expires_at: policy.expires_at,
      max_uses: policy.max_uses,
    }, 201);
  } catch (_) {
    return fail("shares_unavailable", 503);
  }
}
