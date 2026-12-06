/* POSTLAIN native identity backend, source only. Deployment requires owner
 * approval. D1 schema in 0003_native_ecosystem.sql. No credentials embedded.
 */
const te=new TextEncoder(),td=new TextDecoder();
export const ISSUER="https://postlain.com";
export const now=()=>Math.floor(Date.now()/1000);
export const json=(obj,status=200)=>new Response(JSON.stringify(obj),{status,headers:{
 "content-type":"application/json; charset=utf-8","cache-control":"no-store",
 "x-content-type-options":"nosniff","referrer-policy":"no-referrer"}});
export const fail=(message,status=400)=>json({error:message},status);
export const b64=bytes=>btoa(Array.from(bytes,x=>String.fromCharCode(x)).join(""))
 .replace(/\+/g,"-").replace(/\//g,"_").replace(/=+$/,"");
export function decode(s) {
 if(typeof s!=="string"||s.length>32768||!/^[A-Za-z0-9_-]+$/.test(s))
  throw Error("bad_base64");
 const raw=atob(s.replace(/-/g,"+").replace(/_/g,"/")+"=".repeat((4-s.length%4)%4));
 return Uint8Array.from(raw,c=>c.charCodeAt(0));
}
export const hash=async s=>b64(new Uint8Array(await crypto.subtle.digest("SHA-256",te.encode(s))));
export const random=()=>b64(crypto.getRandomValues(new Uint8Array(32)));
export const validDevice=s=>typeof s==="string"&&/^[a-f0-9]{64}$/.test(s);
export const validPlatform=s=>["android","windows","macos","ios","linux"].includes(s);
export function assertJson(request) {
 const type=request.headers.get("content-type")||"";
 if(!type.startsWith("application/json"))throw Error("invalid_content_type");
 const length=Number(request.headers.get("content-length")||0);
 if(!Number.isFinite(length)||length>20000)throw Error("too_large");
}
export async function body(request,maximum=18000) {
 assertJson(request);
 if(!request.body)throw Error("missing_body");
 const reader=request.body.getReader();
 const chunks=[];
 let total=0;
 try {
  while(true) {
   const {done,value}=await reader.read();
   if(done)break;
   total+=value.byteLength;
   if(total>maximum)throw Error("too_large");
   chunks.push(value);
  }
 } finally {reader.releaseLock();}
 const all=new Uint8Array(total);
 let pos=0;
 for(const chunk of chunks){all.set(chunk,pos);pos+=chunk.byteLength;}
 return JSON.parse(td.decode(all));
}
export function nativeEnv(env) {
 return Boolean(env?.POSTLAIN_ID_DB&&
  typeof env.POSTLAIN_NATIVE_GOOGLE_CLIENT_ID==="string"&&
  env.POSTLAIN_NATIVE_GOOGLE_CLIENT_ID.endsWith(".apps.googleusercontent.com"));
}
export const nativeGoogleClientId=env=>env.POSTLAIN_NATIVE_GOOGLE_CLIENT_ID;
export function ensureHost(request) {
 const url=new URL(request.url);
 return url.protocol==="https:"&&url.host==="postlain.com";
}
export async function verifyGoogle(token,expectedNonce,clientId,fetcher=fetch) {
 if(typeof token!=="string"||token.length>16000||
    typeof expectedNonce!=="string"||expectedNonce.length<32)throw Error("invalid_token");
 const p=token.split(".");
 if(p.length!==3)throw Error("jwt_parts");
 const header=JSON.parse(td.decode(decode(p[0])));
 const claims=JSON.parse(td.decode(decode(p[1])));
 if(header.alg!=="RS256"||typeof header.kid!=="string"||
    header.kid.length>128||header.crit||header.jku||header.jwk||header.x5u)
   throw Error("jwt_header");
 const res=await fetcher("https://www.googleapis.com/oauth2/v3/certs",{
  headers:{accept:"application/json"}});
 if(!res.ok)throw Error("jwks_unavailable");
 const keys=(await res.json()).keys;
 const key=Array.isArray(keys)&&keys.find(k=>k.kid===header.kid&&
  k.kty==="RSA"&&k.use==="sig"&&k.alg==="RS256");
 if(!key)throw Error("jwt_key");
 const imported=await crypto.subtle.importKey("jwk",key,{
  name:"RSASSA-PKCS1-v1_5",hash:"SHA-256"},false,["verify"]);
 if(!await crypto.subtle.verify("RSASSA-PKCS1-v1_5",imported,decode(p[2]),
   te.encode(p[0]+"."+p[1])))throw Error("jwt_signature");
 const ts=now();
 if(!["accounts.google.com","https://accounts.google.com"].includes(claims.iss)||
    claims.aud!==clientId||claims.nonce!==expectedNonce||
    !Number.isSafeInteger(claims.exp)||claims.exp<=ts||
    !Number.isSafeInteger(claims.iat)||claims.iat>ts+60||
    claims.iat<ts-86400||typeof claims.sub!=="string"||
    !/^\d{4,32}$/.test(claims.sub)||claims.email_verified!==true||
    typeof claims.email!=="string"||claims.email.length>320||
    !claims.email.includes("@"))throw Error("jwt_claims");
 return {googleSub:claims.sub,email:claims.email};
}
export async function session(request,env) {
 const auth=request.headers.get("authorization")||"";
 if(!/^Bearer [A-Za-z0-9_-]{32,128}$/.test(auth))return null;
 const token=auth.slice(7),ts=now();
 return await env.POSTLAIN_ID_DB.prepare(
  "SELECT ns.user_id,ns.device_hash,ns.platform,ns.expires_at,u.username,u.email "+
  "FROM native_sessions ns JOIN users u ON u.id=ns.user_id "+
  "WHERE ns.token_hash=? AND ns.revoked_at IS NULL AND ns.expires_at>?"
 ).bind(await hash(token),ts).first();
}
export async function signLease(claims,env) {
 const key=env.POSTLAIN_NATIVE_SIGNING_PKCS8;
 const kid=env.POSTLAIN_NATIVE_SIGNING_KID;
 if(typeof key!=="string"||typeof kid!=="string"||
    !/^[A-Za-z0-9_-]{1,48}$/.test(kid))throw Error("signing_unavailable");
 const raw=Uint8Array.from(atob(key),c=>c.charCodeAt(0));
 const privateKey=await crypto.subtle.importKey("pkcs8",raw,
    {name:"Ed25519"},false,["sign"]);
 const encoded=b64(te.encode(JSON.stringify({alg:"EdDSA",typ:"JWT",kid})))+"."+
               b64(te.encode(JSON.stringify(claims)));
 const signature=new Uint8Array(await crypto.subtle.sign("Ed25519",
    privateKey,te.encode(encoded)));
 return encoded+"."+b64(signature);
}
export const LEASE_SECONDS=Object.freeze({
 free:604800,plus:1296000,pro:2592000,elite:5184000,lifetime:31536000
});
