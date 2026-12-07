import {ISSUER,now,json,fail,random,hash,body,validDevice,validPlatform,
 nativeEnv,ensureHost,verifyGoogle,session,signLease,LEASE_SECONDS,nativeGoogleClientId}
 from "./native_security.mjs";

/* Mount these exports under the first-party website's /api/native/* via
 * an owner-reviewed deployment. The existing website session/cookie API
 * remains untouched. Endpoint source is NOT an active deployment. */
const ready=(request,env)=>ensureHost(request)&&nativeEnv(env);
const unavailable=()=>fail("native_identity_unavailable",503);

export async function issueChallenge({request,env}) {
 if(!ready(request,env))return unavailable();
 try{
  const b=await body(request,1024);
  if(!validDevice(b.device_hash)||!validPlatform(b.platform))
   return fail("invalid_device");
  const nonce=random(),ts=now();
  const db=env.POSTLAIN_ID_DB;
  await db.prepare("DELETE FROM native_nonces WHERE expires_at<?")
   .bind(ts).run();
  await db.prepare("INSERT INTO native_nonces(nonce_hash,device_hash,platform,"+
   "created_at,expires_at) VALUES(?,?,?,?,?)")
   .bind(await hash(nonce),b.device_hash,b.platform,ts,ts+300).run();
  return json({nonce,expires_in:300,issuer:ISSUER,
    google_client_id:env.POSTLAIN_NATIVE_GOOGLE_CLIENT_ID});
 }catch(_){return unavailable();}
}

export async function exchangeGoogleIdToken({request,env,verifyGoogleFn=verifyGoogle}) {
 if(!ready(request,env))return unavailable();
 try{
  const b=await body(request,18000);
  if(!validDevice(b.device_hash)||!validPlatform(b.platform)||
     typeof b.nonce!=="string"||!/^[A-Za-z0-9_-]{32,128}$/.test(b.nonce)||
     typeof b.id_token!=="string"||b.id_token.length>16000)
   return fail("invalid_request");
  const db=env.POSTLAIN_ID_DB,ts=now();
  /* D1 DELETE RETURNING is atomic. A nonce cannot be reused even on failure. */
  const challenge=await db.prepare("DELETE FROM native_nonces "+
   "WHERE nonce_hash=? AND expires_at>? RETURNING device_hash,platform")
   .bind(await hash(b.nonce),ts).first();
  if(!challenge||challenge.device_hash!==b.device_hash||
     challenge.platform!==b.platform)return fail("challenge_expired",401);
  const g=await verifyGoogleFn(b.id_token,b.nonce,nativeGoogleClientId(env));
  const userId=crypto.randomUUID();
  await db.prepare("INSERT INTO users(id,google_sub,email,email_verified,created_at,updated_at) "+
   "VALUES(?,?,?,1,?,?) ON CONFLICT(google_sub) DO UPDATE SET "+
   "email=excluded.email,updated_at=excluded.updated_at")
   .bind(userId,g.googleSub,g.email,ts,ts).run();
  const user=await db.prepare("SELECT id,username FROM users WHERE google_sub=?")
   .bind(g.googleSub).first();
  if(!user)return unavailable();
  const existing=await db.prepare("SELECT device_hash FROM devices "+
   "WHERE user_id=? AND platform=?").bind(user.id,b.platform).first();
  if(existing&&existing.device_hash!==b.device_hash)
   return fail("transfer_requires_approval",409);
  if(!existing) {
   const inserted=await db.prepare("INSERT INTO devices(user_id,platform,"+
    "device_hash,label,created_at,updated_at) VALUES(?,?,?,NULL,?,?) "+
    "ON CONFLICT(user_id,platform) DO NOTHING")
    .bind(user.id,b.platform,b.device_hash,ts,ts).run();
   if(inserted.meta?.changes!==1) {
    const actual=await db.prepare("SELECT device_hash FROM devices "+
     "WHERE user_id=? AND platform=?").bind(user.id,b.platform).first();
    if(!actual||actual.device_hash!==b.device_hash)
     return fail("transfer_requires_approval",409);
   }
  }
  const token=random();
  await db.prepare("INSERT INTO native_sessions(token_hash,user_id,platform,"+
   "device_hash,created_at,expires_at) VALUES(?,?,?,?,?,?)")
   .bind(await hash(token),user.id,b.platform,b.device_hash,ts,ts+604800).run();
  return json({access_token:token,token_type:"Bearer",expires_in:604800,
    subject:user.id,username:user.username,platform:b.platform});
 }catch(_){return unavailable();}
}
export async function getNativeProfile({request,env}) {
 if(!ready(request,env))return unavailable();
 try{
  const user=await session(request,env);
  if(!user)return fail("not_authenticated",401);
  return json({subject:user.user_id,username:user.username,
     device_platform:user.platform,server_time:now()});
 }catch(_){return unavailable();}
}
export async function enrollNativeUsername({request,env}) {
 if(!ready(request,env))return unavailable();
 try{
  const user=await session(request,env);
  if(!user)return fail("not_authenticated",401);
  const b=await body(request,512);
  const username=typeof b.username==="string"?b.username.trim():"";
  if(!/^[A-Za-z0-9_]{3,24}$/.test(username))return fail("invalid_username");
  const db=env.POSTLAIN_ID_DB,ts=now();
  const changed=await db.prepare("UPDATE users SET username=?,updated_at=? "+
    "WHERE id=? AND username IS NULL AND NOT EXISTS ("+
    "SELECT 1 FROM users WHERE lower(username)=lower(?) AND id<>?)")
    .bind(username,ts,user.user_id,username,user.user_id).run();
  if(changed.meta?.changes===1)return json({username,immutable:true});
  const current=await db.prepare("SELECT username FROM users WHERE id=?")
    .bind(user.user_id).first();
  if(current?.username)return fail("username_already_set",409);
  return fail("username_unavailable",409);
 }catch(_){return unavailable();}
}

export async function nativeLogout({request,env}) {
 if(!ready(request,env))return unavailable();
 try{
  const user=await session(request,env);
  if(!user)return fail("not_authenticated",401);
  const token=request.headers.get("authorization").slice(7);
  await env.POSTLAIN_ID_DB.prepare(
    "UPDATE native_sessions SET revoked_at=? WHERE token_hash=? AND revoked_at IS NULL"
   ).bind(now(),await hash(token)).run();
  return json({signed_out:true});
 }catch(_){return unavailable();}
}
export async function signedEntitlement({request,env}) {
 if(!ready(request,env))return unavailable();
 try{
  const user=await session(request,env);
  if(!user)return fail("not_authenticated",401);
  const db=env.POSTLAIN_ID_DB,ts=now();
  const grant=await db.prepare("SELECT tier,revision,expires_at,scope FROM entitlements "+
    "WHERE user_id=? AND status='active' AND expires_at>? "+
    "ORDER BY revision DESC LIMIT 1").bind(user.user_id,ts).first();
  const tier=grant&&LEASE_SECONDS[grant.tier]?grant.tier:"free";
  // The online session authenticates issuance only. The signed offline lease is
  // intentionally allowed to outlive that session, bounded by the tier policy
  // and, for paid tiers, the authoritative paid entitlement expiry.
  const expires=Math.min(ts+LEASE_SECONDS[tier],
    grant?grant.expires_at:Number.MAX_SAFE_INTEGER);
  if(expires<=ts)return fail("lease_unavailable",503);
  const claims={iss:ISSUER,aud:"postlain-native",sub:user.user_id,
    device:user.device_hash,platform:user.platform,
    tier,scope:grant?grant.scope:0,rev:grant?grant.revision:1,
    iat:ts,nbf:ts,exp:expires,jti:random()};
  const compact=await signLease(claims,env);
  return json({lease:compact,format:"EdDSA-JWS",expires_at:expires});
 }catch(_){return unavailable();}
}
/* Phone verification uses a separately owner-approved service binding.
 * No provider configured means NO OTP, NO SMS and no cost. */
export async function phoneStart({request,env}) {
 if(!ready(request,env))return unavailable();
 if(!env.POSTLAIN_PHONE_SERVICE)return fail("phone_provider_unavailable",503);
 try{
  const user=await session(request,env);
  if(!user)return fail("not_authenticated",401);
  const b=await body(request,512);
  if(b.explicit_consent!==true||typeof b.phone!=="string"||
     !/^\+[1-9]\d{7,14}$/.test(b.phone))return fail("consent_or_phone_invalid");
  const response=await env.POSTLAIN_PHONE_SERVICE.fetch(
   "https://phone.internal/start",{method:"POST",
   headers:{"content-type":"application/json"},
   body:JSON.stringify({subject:user.user_id,phone:b.phone,consent:true})});
  if(!response.ok)return fail("phone_provider_unavailable",503);
  const value=await response.json();
  if(typeof value.challenge_id!=="string"||
     !/^[A-Za-z0-9_-]{16,128}$/.test(value.challenge_id))
    return fail("provider_invalid_response",503);
  return json({challenge_id:value.challenge_id,status:"pending"});
 }catch(_){return unavailable();}
}
export async function phoneConfirm({request,env}) {
 if(!ready(request,env))return unavailable();
 if(!env.POSTLAIN_PHONE_SERVICE)return fail("phone_provider_unavailable",503);
 try{
  const user=await session(request,env);
  if(!user)return fail("not_authenticated",401);
  const b=await body(request,1024);
  if(typeof b.challenge_id!=="string"||
     !/^[A-Za-z0-9_-]{16,128}$/.test(b.challenge_id)||
     typeof b.code!=="string"||!/^[0-9]{4,10}$/.test(b.code))
    return fail("invalid_challenge");
  const response=await env.POSTLAIN_PHONE_SERVICE.fetch(
   "https://phone.internal/confirm",{method:"POST",
   headers:{"content-type":"application/json"},
   body:JSON.stringify({subject:user.user_id,challenge_id:b.challenge_id,code:b.code})});
  if(!response.ok)return fail("verification_failed",403);
  const proof=await response.json();
  /* Private service binding is the trusted provider boundary. Do not
   * accept client-supplied verified=true or raw phone number as proof. */
  if(proof.verified!==true||proof.subject!==user.user_id||
     !Number.isSafeInteger(proof.verified_at)||proof.verified_at>now()||
     proof.verified_at<now()-300)return fail("verification_failed",403);
  await env.POSTLAIN_ID_DB.prepare("UPDATE users SET phone_verified_at=? "+
   "WHERE id=?").bind(proof.verified_at,user.user_id).run();
  return json({phone_verified:true});
 }catch(_){return unavailable();}
}
