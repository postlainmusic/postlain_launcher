import {now,json,fail,random,hash,body,validDevice,validPlatform,nativeEnv,ensureHost,session}
 from "./native_security.mjs";

const ready=(request,env)=>ensureHost(request)&&nativeEnv(env);
const unavailable=()=>fail("native_identity_unavailable",503);

export async function beginDeviceTransfer({request,env}) {
 if(!ready(request,env))return unavailable();
 try {
  const current=await session(request,env);
  if(!current)return fail("not_authenticated",401);
  const b=await body(request,512);
  if(!validDevice(b.to_device_hash)||!validPlatform(b.platform)||
     b.platform!==current.platform||b.to_device_hash===current.device_hash)
    return fail("invalid_transfer");
  const ts=now(),token=random(),db=env.POSTLAIN_ID_DB;
  await db.prepare("DELETE FROM native_device_transfers WHERE expires_at<? OR consumed_at IS NOT NULL")
   .bind(ts).run();
  await db.prepare("INSERT INTO native_device_transfers(token_hash,user_id,platform,"+
   "from_device_hash,to_device_hash,created_at,expires_at) VALUES(?,?,?,?,?,?,?)")
   .bind(await hash(token),current.user_id,current.platform,current.device_hash,
     b.to_device_hash,ts,ts+600).run();
  return json({transfer_token:token,expires_in:600,platform:current.platform});
 } catch(_) { return unavailable(); }
}

export async function completeDeviceTransfer({request,env}) {
 if(!ready(request,env))return unavailable();
 try {
  const b=await body(request,1024);
  if(typeof b.transfer_token!=="string"||
     !/^[A-Za-z0-9_-]{32,128}$/.test(b.transfer_token)||
     !validDevice(b.device_hash)||!validPlatform(b.platform))
    return fail("invalid_transfer");
  const ts=now(),db=env.POSTLAIN_ID_DB;
  const transfer=await db.prepare("UPDATE native_device_transfers SET consumed_at=? "+
   "WHERE token_hash=? AND to_device_hash=? AND platform=? AND consumed_at IS NULL "+
   "AND expires_at>? RETURNING user_id,from_device_hash")
   .bind(ts,await hash(b.transfer_token),b.device_hash,b.platform,ts).first();
  if(!transfer)return fail("transfer_expired",401);

  await db.batch([
   db.prepare("UPDATE native_sessions SET revoked_at=? WHERE user_id=? AND platform=? "+
    "AND revoked_at IS NULL").bind(ts,transfer.user_id,b.platform),
   db.prepare("UPDATE devices SET device_hash=?,updated_at=? WHERE user_id=? AND platform=? "+
    "AND device_hash=?").bind(b.device_hash,ts,transfer.user_id,b.platform,transfer.from_device_hash)
  ]);
  const device=await db.prepare("SELECT device_hash FROM devices WHERE user_id=? AND platform=?")
   .bind(transfer.user_id,b.platform).first();
  if(!device||device.device_hash!==b.device_hash)return fail("transfer_conflict",409);
  return json({transferred:true,old_device_revoked:true,platform:b.platform});
 } catch(_) { return unavailable(); }
}
