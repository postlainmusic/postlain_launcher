import {now, json, fail, body, session} from "../../../../_lib/native_security.mjs";
import {randomCode, sha256Hex} from "../../../../_lib/native_social.mjs";
import {CONTINUITY_PAIR_TTL_SEC, sanitizeLanHint} from "../../../../_lib/native_continuity.mjs";

export async function onRequestPost({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  let payload;
  try {
    payload = await body(request, 2048);
  } catch (_) {
    return fail("invalid_json", 400);
  }

  const initiatorDeviceId = typeof payload?.device_id === "string" && payload.device_id.trim()
    ? payload.device_id.trim().slice(0, 128)
    : (typeof user.device_hash === "string" ? user.device_hash : "");
  if (!initiatorDeviceId) return fail("invalid_device_id", 400);

  const lanHint = sanitizeLanHint(payload?.lan_hint ?? payload?.lanHint);

  try {
    const pairId = crypto.randomUUID();
    const code = randomCode(6);
    const codeHash = await sha256Hex(code);
    const ts = now();
    const expiresAt = ts + CONTINUITY_PAIR_TTL_SEC;
    await db.prepare(
      "INSERT INTO native_continuity_pairs(" +
      "pair_id, code_hash, owner_subject, initiator_device_id, lan_hint_json, state, created_at, expires_at" +
      ") VALUES(?, ?, ?, ?, ?, 'pending', ?, ?)"
    ).bind(
      pairId,
      codeHash,
      user.user_id,
      initiatorDeviceId,
      lanHint ? JSON.stringify(lanHint) : null,
      ts,
      expiresAt,
    ).run();
    return json({pair_id: pairId, code, state: "pending", expires_at: expiresAt, lan_hint: lanHint}, 201);
  } catch (_) {
    return fail("continuity_unavailable", 503);
  }
}
