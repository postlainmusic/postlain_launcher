import test from "node:test";
import assert from "node:assert/strict";
import {
  canonicalPair,
  validateCodeRedemption,
  normalizePresence,
  sha256Hex,
  randomCode,
} from "./native_social.mjs";
import {
  buildSharePolicy,
  canResolveShare,
  canRevokeShare,
} from "./native_shares.mjs";
import {
  sanitizeLanHint,
  canAcceptPair,
  canRevokePair,
} from "./native_continuity.mjs";
import {hash} from "./native_security.mjs";
import worker from "../../../../../product/cloudflare/worker.js";
import {onRequestPost as socialCodeCreate} from "../api/native/social/code/create.js";
import {onRequestPost as socialCodeRedeem} from "../api/native/social/code/redeem.js";
import {onRequestGet as socialFriends} from "../api/native/social/friends.js";
import {onRequestPost as socialPresence} from "../api/native/social/presence.js";
import {onRequestPost as socialInviteSend} from "../api/native/social/invite/send.js";
import {onRequestGet as socialInviteList} from "../api/native/social/invite/list.js";
import {onRequestPost as sharesCreate} from "../api/native/shares/create.js";
import {onRequestGet as sharesList} from "../api/native/shares/list.js";
import {onRequestGet as sharesResolve} from "../api/native/shares/resolve.js";
import {onRequestPost as sharesRevoke} from "../api/native/shares/revoke.js";
import {onRequestPost as continuityStart} from "../api/native/continuity/pair/start.js";
import {onRequestPost as continuityAccept} from "../api/native/continuity/pair/accept.js";
import {onRequestGet as continuityStatus} from "../api/native/continuity/pair/status.js";
import {onRequestPost as continuityRevoke} from "../api/native/continuity/pair/revoke.js";

test("social: friend code rejects replay, expiry, and self-redeem", () => {
  const now = 1_700_000_000;
  const base = { issuer_subject: "u_a", expires_at: now + 60, used_at: null };
  assert.deepEqual(validateCodeRedemption(base, "u_b", now), { ok: true, pair: ["u_a", "u_b"] });
  assert.deepEqual(validateCodeRedemption({ ...base, used_at: now - 1 }, "u_b", now), { ok: false, error: "code_already_used" });
  assert.deepEqual(validateCodeRedemption({ ...base, expires_at: now }, "u_b", now), { ok: false, error: "code_expired" });
  assert.deepEqual(validateCodeRedemption(base, "u_a", now), { ok: false, error: "cannot_add_self" });
  assert.throws(() => canonicalPair("u_a", "u_a"));
});

test("social: presence normalizes status and strips game fields when not playing", () => {
  const now = 1_700_000_000;
  const playing = normalizePresence({ status: "playing", gameId: "g1", gameTitle: "Demo" }, now);
  assert.equal(playing.status, "playing");
  assert.equal(playing.game_id, "g1");
  const away = normalizePresence({ status: "away", gameId: "g1", gameTitle: "Demo" }, now);
  assert.equal(away.game_id, null);
  assert.equal(away.game_title, null);
});

test("social: randomCode and sha256Hex produce deterministic valid hex", async () => {
  const code = randomCode(6);
  assert.equal(code.length, 12);
  const hash = await sha256Hex(code);
  assert.match(hash, /^[0-9a-f]{64}$/);
});

test("shares: revocable friend and guest access enforcement", () => {
  const now = 1_700_000_000;
  const policy = buildSharePolicy({ audience: "friend", ttlSec: 120, maxUses: 2, targetType: "studio_report" }, now);
  const share = { ...policy, owner_subject: "u_owner" };

  assert.equal(canResolveShare(share, { viewerSubject: null, isFriend: false, nowSec: now }).ok, false);
  assert.equal(canResolveShare(share, { viewerSubject: "u_stranger", isFriend: false, nowSec: now }).error, "friend_required");
  assert.equal(canResolveShare(share, { viewerSubject: "u_friend", isFriend: true, nowSec: now }).ok, true);
  assert.equal(canResolveShare({ ...share, revoked_at: now - 1 }, { viewerSubject: "u_friend", isFriend: true, nowSec: now }).error, "share_revoked");
  assert.equal(canResolveShare({ ...share, uses_count: 2 }, { viewerSubject: "u_friend", isFriend: true, nowSec: now }).error, "share_exhausted");
  assert.equal(canRevokeShare(share, "u_stranger").error, "forbidden");
  assert.equal(canRevokeShare(share, "u_owner").ok, true);
});

test("continuity: LAN hint sanitization and cross-account pairing rejection", () => {
  const now = 1_700_000_000;
  assert.deepEqual(sanitizeLanHint({ host: "192.168.1.42", port: 47800, proto: "udp" }), {
    host: "192.168.1.42", port: 47800, proto: "udp",
  });
  assert.equal(sanitizeLanHint({ host: "192.168.1.42", port: 99999 }), null);

  const pair = { owner_subject: "u_a", initiator_device_id: "phone_1", state: "pending", expires_at: now + 60, revoked_at: null };
  assert.equal(canAcceptPair(pair, { ownerSubject: "u_b", peerDeviceId: "win_1", nowSec: now }).error, "forbidden");
  assert.equal(canAcceptPair(pair, { ownerSubject: "u_a", peerDeviceId: "phone_1", nowSec: now }).error, "invalid_peer_device");
  assert.equal(canAcceptPair(pair, { ownerSubject: "u_a", peerDeviceId: "win_1", nowSec: now }).ok, true);
  assert.equal(canRevokePair(pair, "u_b").error, "forbidden");
  assert.equal(canRevokePair(pair, "u_a").ok, true);
});

test("worker /v1/flags: falls back cleanly to defaults when FLAGSHIP is absent", async () => {
  const res = await worker.fetch(new Request("https://downloads.postlain.com/v1/flags"), {});
  assert.equal(res.status, 200);
  const data = await res.json();
  assert.equal(data.source, "defaults");
  assert.deepEqual(data.flags, {
    overlay_ribbon_v2: false,
    media3_studio: false,
    continuity_lan: false,
    creator_android: false,
    sharing_revocable: false,
  });
});

test("worker /v1/flags: reads FLAGSHIP binding with context and survives runtime errors", async () => {
  const seen = [];
  const env = {
    FLAGSHIP: {
      async getBooleanValue(key, fallback, context) {
        seen.push({ key, fallback, context });
        return key === "overlay_ribbon_v2" || key === "sharing_revocable";
      },
    },
  };
  const res = await worker.fetch(
    new Request("https://downloads.postlain.com/v1/flags?targetingKey=u_42&platform=windows&version=1.2.0"),
    env,
  );
  assert.equal(res.status, 200);
  const data = await res.json();
  assert.equal(data.source, "flagship");
  assert.equal(data.flags.overlay_ribbon_v2, true);
  assert.equal(data.flags.sharing_revocable, true);
  assert.equal(data.flags.media3_studio, false);
  assert.equal(seen.length, 5);
  assert.deepEqual(seen[0].context, { targetingKey: "u_42", platform: "windows", version: "1.2.0" });

  const broken = await worker.fetch(
    new Request("https://downloads.postlain.com/v1/flags"),
    { FLAGSHIP: { async getBooleanValue() { throw new Error("boom"); } } },
  );
  assert.equal(broken.status, 200);
  const brokenData = await broken.json();
  assert.equal(brokenData.source, "defaults");
  assert.equal(brokenData.flags.overlay_ribbon_v2, false);

  const methodRes = await worker.fetch(
    new Request("https://downloads.postlain.com/v1/flags", { method: "POST" }),
    {},
  );
  assert.equal(methodRes.status, 405);
});

const TOKEN_A = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
const TOKEN_B = "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB";

function makeMockDb(sessionRows = new Map()) {
  const friendCodes = new Map();
  const friendships = new Set();
  const presence = new Map();
  const invites = new Map();
  const shares = new Map();
  const pairs = new Map();

  const pairKey = (a, b) => `${a}|${b}`;

  return {
    prepare(sql) {
      let args = [];
      const stmt = {
        bind(...params) {
          args = params;
          return stmt;
        },
        async first() {
          if (sql.includes("FROM native_sessions")) {
            const [tokenHash, ts] = args;
            const row = sessionRows.get(tokenHash);
            return row && row.expires_at > ts ? row : null;
          }
          if (sql.includes("FROM native_friend_codes")) {
            return friendCodes.get(args[0]) ?? null;
          }
          if (sql.includes("FROM native_friendships WHERE subject_a=?")) {
            return friendships.has(pairKey(args[0], args[1])) ? { ok: 1 } : null;
          }
          if (sql.includes("FROM native_shares WHERE token_hash=?")) {
            for (const s of shares.values()) {
              if (s.token_hash === args[0]) return { ...s };
            }
            return null;
          }
          if (sql.includes("FROM native_shares WHERE share_id=?")) {
            const s = shares.get(args[0]);
            return s ? { ...s } : null;
          }
          if (sql.includes("FROM native_continuity_pairs WHERE code_hash=?")) {
            for (const p of pairs.values()) {
              if (p.code_hash === args[0]) return { ...p };
            }
            return null;
          }
          if (sql.includes("FROM native_continuity_pairs WHERE pair_id=?")) {
            const p = pairs.get(args[0]);
            return p ? { ...p } : null;
          }
          return null;
        },
        async all() {
          if (sql.includes("FROM native_friendships f")) {
            const subject = args[0];
            const out = [];
            for (const key of friendships) {
              const [a, b] = key.split("|");
              if (a === subject || b === subject) {
                const other = a === subject ? b : a;
                const p = presence.get(other);
                out.push({ subject: other, created_at: 1, ...(p ?? {}) });
              }
            }
            return { results: out };
          }
          if (sql.includes("FROM native_game_invites")) {
            const [toSubject, ts] = args;
            const results = [...invites.values()].filter(
              (i) => i.to_subject === toSubject && i.expires_at > ts && i.status === "pending",
            );
            return { results };
          }
          if (sql.includes("FROM native_shares WHERE owner_subject=?")) {
            return { results: [...shares.values()].filter((s) => s.owner_subject === args[0]) };
          }
          if (sql.includes("FROM native_continuity_pairs WHERE owner_subject=?")) {
            return { results: [...pairs.values()].filter((p) => p.owner_subject === args[0]) };
          }
          return { results: [] };
        },
        async run() {
          if (sql.includes("INSERT INTO native_friend_codes")) {
            const [code_hash, issuer_subject, created_at, expires_at] = args;
            friendCodes.set(code_hash, { code_hash, issuer_subject, created_at, expires_at, used_at: null, used_by_subject: null });
            return { meta: { changes: 1 } };
          }
          if (sql.includes("UPDATE native_friend_codes SET used_by_subject=?")) {
            const [used_by_subject, used_at, code_hash, ts] = args;
            const row = friendCodes.get(code_hash);
            if (!row || row.used_at != null || row.expires_at <= ts) return { meta: { changes: 0 } };
            row.used_by_subject = used_by_subject;
            row.used_at = used_at;
            return { meta: { changes: 1 } };
          }
          if (sql.includes("INSERT OR IGNORE INTO native_friendships")) {
            friendships.add(pairKey(args[0], args[1]));
            return { meta: { changes: 1 } };
          }
          if (sql.includes("INSERT INTO native_presence")) {
            const [subject, status, game_id, game_title, updated_at, expires_at] = args;
            presence.set(subject, { subject, status, game_id, game_title, updated_at, expires_at });
            return { meta: { changes: 1 } };
          }
          if (sql.includes("INSERT INTO native_game_invites")) {
            const [invite_id, from_subject, to_subject, game_id, game_title, created_at, expires_at] = args;
            invites.set(invite_id, { invite_id, from_subject, to_subject, game_id, game_title, created_at, expires_at, status: "pending" });
            return { meta: { changes: 1 } };
          }
          if (sql.includes("INSERT INTO native_shares")) {
            const [share_id, token_hash, owner_subject, target_type, payload_meta_json, audience, created_at, expires_at, revoked_at, max_uses, uses_count] = args;
            shares.set(share_id, { share_id, token_hash, owner_subject, target_type, payload_meta_json, audience, created_at, expires_at, revoked_at, max_uses, uses_count });
            return { meta: { changes: 1 } };
          }
          if (sql.includes("UPDATE native_shares SET uses_count=uses_count+1")) {
            const [share_id, ts] = args;
            const s = shares.get(share_id);
            if (!s || s.revoked_at != null || s.expires_at <= ts || s.uses_count >= s.max_uses) return { meta: { changes: 0 } };
            s.uses_count += 1;
            return { meta: { changes: 1 } };
          }
          if (sql.includes("UPDATE native_shares SET revoked_at=")) {
            const [revoked_at, share_id, owner_subject] = args;
            const s = shares.get(share_id);
            if (!s || s.owner_subject !== owner_subject) return { meta: { changes: 0 } };
            s.revoked_at = s.revoked_at ?? revoked_at;
            return { meta: { changes: 1 } };
          }
          if (sql.includes("INSERT INTO native_continuity_pairs")) {
            const [pair_id, code_hash, owner_subject, initiator_device_id, lan_hint_json, created_at, expires_at] = args;
            pairs.set(pair_id, { pair_id, code_hash, owner_subject, initiator_device_id, peer_device_id: null, lan_hint_json, state: "pending", created_at, expires_at, revoked_at: null });
            return { meta: { changes: 1 } };
          }
          if (sql.includes("UPDATE native_continuity_pairs SET state='active'")) {
            const [peer_device_id, lan_hint_json, pair_id, ts] = args;
            const p = pairs.get(pair_id);
            if (!p || p.state !== "pending" || p.revoked_at != null || p.expires_at <= ts) return { meta: { changes: 0 } };
            p.state = "active";
            p.peer_device_id = peer_device_id;
            if (lan_hint_json != null) p.lan_hint_json = lan_hint_json;
            return { meta: { changes: 1 } };
          }
          if (sql.includes("UPDATE native_continuity_pairs SET state='revoked'")) {
            const [revoked_at, pair_id, owner_subject] = args;
            const p = pairs.get(pair_id);
            if (!p || p.owner_subject !== owner_subject) return { meta: { changes: 0 } };
            p.state = "revoked";
            p.revoked_at = p.revoked_at ?? revoked_at;
            return { meta: { changes: 1 } };
          }
          return { meta: { changes: 0 } };
        },
      };
      return stmt;
    },
  };
}

function jsonReq(url, method, bodyObj, token) {
  const headers = { "content-type": "application/json" };
  if (token) headers.authorization = `Bearer ${token}`;
  return new Request(url, {
    method,
    headers,
    body: method === "POST" ? JSON.stringify(bodyObj ?? {}) : undefined,
  });
}

test("routes: fail-closed DB and bearer auth checks across social, shares, continuity", async () => {
  const db = makeMockDb(new Map());
  const noDbHandlers = [
    [socialCodeCreate, "POST"],
    [socialCodeRedeem, "POST"],
    [socialFriends, "GET"],
    [socialPresence, "POST"],
    [socialInviteSend, "POST"],
    [socialInviteList, "GET"],
    [sharesCreate, "POST"],
    [sharesList, "GET"],
    [sharesResolve, "GET"],
    [sharesRevoke, "POST"],
    [continuityStart, "POST"],
    [continuityAccept, "POST"],
    [continuityStatus, "GET"],
    [continuityRevoke, "POST"],
  ];

  for (const [handler, method] of noDbHandlers) {
    const res = await handler({ request: jsonReq("https://postlain.com/api/native/test", method, {}), env: {} });
    assert.equal(res.status, 503);
  }

  const authHandlers = noDbHandlers.filter(([h]) => h !== sharesResolve);
  for (const [handler, method] of authHandlers) {
    const res = await handler({ request: jsonReq("https://postlain.com/api/native/test", method, {}), env: { DB: db } });
    assert.equal(res.status, 401);
  }

  const badResolve = await sharesResolve({ request: new Request("https://postlain.com/api/native/shares/resolve"), env: { DB: db } });
  assert.equal(badResolve.status, 400);
});

test("routes: end-to-end validation and lifecycle with mock D1", async () => {
  const future = Math.floor(Date.now() / 1000) + 3600;
  const sessions = new Map([
    [await hash(TOKEN_A), { user_id: "u_a", device_hash: "dev_a", platform: "windows", expires_at: future }],
    [await hash(TOKEN_B), { user_id: "u_b", device_hash: "dev_b", platform: "android", expires_at: future }],
  ]);
  const env = { DB: makeMockDb(sessions) };

  // Social: create code -> redeem -> replay rejected -> presence -> invite -> list
  const codeRes = await socialCodeCreate({ request: jsonReq("https://postlain.com/api/native/social/code/create", "POST", {}, TOKEN_A), env });
  assert.equal(codeRes.status, 201);
  const { code } = await codeRes.json();

  const badCodeRes = await socialCodeRedeem({ request: jsonReq("https://postlain.com/api/native/social/code/redeem", "POST", { code: "!" }, TOKEN_B), env });
  assert.equal(badCodeRes.status, 400);

  const redeemRes = await socialCodeRedeem({ request: jsonReq("https://postlain.com/api/native/social/code/redeem", "POST", { code }, TOKEN_B), env });
  assert.equal(redeemRes.status, 200);

  const replayRes = await socialCodeRedeem({ request: jsonReq("https://postlain.com/api/native/social/code/redeem", "POST", { code }, TOKEN_B), env });
  assert.equal(replayRes.status, 409);

  assert.equal((await socialPresence({ request: jsonReq("https://postlain.com/api/native/social/presence", "POST", { status: "playing", gameId: "g1", gameTitle: "Demo" }, TOKEN_B), env })).status, 200);
  const friendsData = await (await socialFriends({ request: jsonReq("https://postlain.com/api/native/social/friends", "GET", null, TOKEN_A), env })).json();
  assert.equal(friendsData.friends.length, 1);

  assert.equal((await socialInviteSend({ request: jsonReq("https://postlain.com/api/native/social/invite/send", "POST", { to_subject: "u_b", game_id: "g1", game_title: "Demo" }, TOKEN_A), env })).status, 201);
  const invitesData = await (await socialInviteList({ request: jsonReq("https://postlain.com/api/native/social/invite/list", "GET", null, TOKEN_B), env })).json();
  assert.equal(invitesData.invites.length, 1);

  // Shares: create friend share -> unauth 401 -> friend 200 -> list -> revoke -> 410
  const shareRes = await sharesCreate({ request: jsonReq("https://postlain.com/api/native/shares/create", "POST", { audience: "friend", targetType: "clip", maxUses: 2, meta: { id: "c1" } }, TOKEN_A), env });
  assert.equal(shareRes.status, 201);
  const share = await shareRes.json();

  assert.equal((await sharesResolve({ request: new Request(`https://postlain.com/api/native/shares/resolve?token=${share.token}`), env })).status, 401);
  assert.equal((await sharesResolve({ request: jsonReq(`https://postlain.com/api/native/shares/resolve?token=${share.token}`, "GET", null, TOKEN_B), env })).status, 200);
  assert.equal((await (await sharesList({ request: jsonReq("https://postlain.com/api/native/shares/list", "GET", null, TOKEN_A), env })).json()).shares.length, 1);
  assert.equal((await sharesRevoke({ request: jsonReq("https://postlain.com/api/native/shares/revoke", "POST", { share_id: share.share_id }, TOKEN_A), env })).status, 200);
  assert.equal((await sharesResolve({ request: jsonReq(`https://postlain.com/api/native/shares/resolve?token=${share.token}`, "GET", null, TOKEN_B), env })).status, 410);

  // Continuity: start -> accept (cross-account 403) -> accept (same owner different device 200) -> status -> revoke
  const startRes = await continuityStart({ request: jsonReq("https://postlain.com/api/native/continuity/pair/start", "POST", { device_id: "win_1", lan_hint: { host: "192.168.1.10", port: 47800, proto: "udp" } }, TOKEN_A), env });
  assert.equal(startRes.status, 201);
  const pair = await startRes.json();

  assert.equal((await continuityAccept({ request: jsonReq("https://postlain.com/api/native/continuity/pair/accept", "POST", { code: pair.code, device_id: "phone_b" }, TOKEN_B), env })).status, 403);
  assert.equal((await continuityAccept({ request: jsonReq("https://postlain.com/api/native/continuity/pair/accept", "POST", { code: pair.code, device_id: "phone_a" }, TOKEN_A), env })).status, 200);
  const statusData = await (await continuityStatus({ request: jsonReq(`https://postlain.com/api/native/continuity/pair/status?pair_id=${pair.pair_id}`, "GET", null, TOKEN_A), env })).json();
  assert.equal(statusData.pair.state, "active");
  assert.equal((await continuityRevoke({ request: jsonReq("https://postlain.com/api/native/continuity/pair/revoke", "POST", { pair_id: pair.pair_id }, TOKEN_A), env })).status, 200);
});
