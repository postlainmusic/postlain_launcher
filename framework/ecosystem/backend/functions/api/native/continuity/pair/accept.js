import {now, json, fail, body, session} from "../../../../_lib/native_security.mjs";
import {sha256Hex} from "../../../../_lib/native_social.mjs";
import {canAcceptPair, sanitizeLanHint} from "../../../../_lib/native_continuity.mjs";

const STATUS = {
  pair_not_found: 404,
  pair_revoked: 410,
  pair_expired: 410,
  pair_not_pending: 409,
  forbidden: 403,
  invalid_peer_device: 400,
};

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

  const rawCode = typeof payload?.code === "string" ? payload.code.trim().toUpperCase() : "";
  if (!/^[A-Z0-9]{6,32}$/.test(rawCode)) return fail("invalid_code", 400);

  const peerDeviceId = typeof payload?.device_id === "string" && payload.device_id.trim()
    ? payload.device_id.trim().slice(0, 128)
    : (typeof user.device_hash === "string" ? user.device_hash : "");
  const lanHint = sanitizeLanHint(payload?.lan_hint ?? payload?.lanHint);

  try {
    const codeHash = await sha256Hex(rawCode);
    const ts = now();
    const pair = await db.prepare(
      "SELECT pair_id, owner_subject, initiator_device_id, lan_hint_json, state, expires_at, revoked_at " +
      "FROM native_continuity_pairs WHERE code_hash=?"
    ).bind(codeHash).first();
    const check = canAcceptPair(pair, {
      ownerSubject: user.user_id,
      peerDeviceId,
      nowSec: ts,
    });
    if (!check.ok) return fail(check.error, STATUS[check.error] || 400);

    const updated = await db.prepare(
      "UPDATE native_continuity_pairs SET state='active', peer_device_id=?, lan_hint_json=COALESCE(?, lan_hint_json) " +
      "WHERE pair_id=? AND state='pending' AND revoked_at IS NULL AND expires_at>?"
    ).bind(peerDeviceId, lanHint ? JSON.stringify(lanHint) : null, pair.pair_id, ts).run();
    if (updated.meta?.changes !== 1) return fail("pair_not_pending", 409);

    let effectiveHint = lanHint;
    if (!effectiveHint && pair.lan_hint_json) {
      try {
        effectiveHint = JSON.parse(pair.lan_hint_json);
      } catch (_) {
        effectiveHint = null;
      }
    }
    return json({
      ok: true,
      pair_id: pair.pair_id,
      state: "active",
      initiator_device_id: pair.initiator_device_id,
      peer_device_id: peerDeviceId,
      lan_hint: effectiveHint,
    });
  } catch (_) {
    return fail("continuity_unavailable", 503);
  }
}
