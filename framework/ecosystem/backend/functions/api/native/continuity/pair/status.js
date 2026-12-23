import {json, fail, session} from "../../../../_lib/native_security.mjs";

function formatPair(row) {
  let lanHint = null;
  if (row.lan_hint_json) {
    try {
      lanHint = JSON.parse(row.lan_hint_json);
    } catch (_) {
      lanHint = null;
    }
  }
  return {
    pair_id: row.pair_id,
    initiator_device_id: row.initiator_device_id,
    peer_device_id: row.peer_device_id,
    lan_hint: lanHint,
    state: row.state,
    created_at: row.created_at,
    expires_at: row.expires_at,
    revoked_at: row.revoked_at,
  };
}

export async function onRequestGet({request, env}) {
  const db = env?.DB || env?.POSTLAIN_ID_DB;
  if (!db) return fail("database_unavailable", 503);
  const user = await session(request, {...env, POSTLAIN_ID_DB: db});
  if (!user) return fail("not_authenticated", 401);

  const url = new URL(request.url);
  const pairId = (url.searchParams.get("pair_id") || url.searchParams.get("pairId") || "").trim();

  try {
    if (!pairId) {
      const result = await db.prepare(
        "SELECT pair_id, owner_subject, initiator_device_id, peer_device_id, lan_hint_json, state, created_at, expires_at, revoked_at " +
        "FROM native_continuity_pairs WHERE owner_subject=? ORDER BY created_at DESC LIMIT 20"
      ).bind(user.user_id).all();
      return json({pairs: (result?.results ?? []).map(formatPair)});
    }

    const pair = await db.prepare(
      "SELECT pair_id, owner_subject, initiator_device_id, peer_device_id, lan_hint_json, state, created_at, expires_at, revoked_at " +
      "FROM native_continuity_pairs WHERE pair_id=?"
    ).bind(pairId).first();
    if (!pair) return fail("pair_not_found", 404);
    if (pair.owner_subject !== user.user_id) return fail("forbidden", 403);
    return json({pair: formatPair(pair)});
  } catch (_) {
    return fail("continuity_unavailable", 503);
  }
}
