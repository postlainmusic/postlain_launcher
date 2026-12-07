import assert from "node:assert/strict";
import {webcrypto} from "node:crypto";
if(!globalThis.crypto)globalThis.crypto=webcrypto;
import {exchangeGoogleIdToken} from "./native_identity.mjs";
import {verifyGoogle} from "./native_security.mjs";
import {completeDeviceTransfer} from "./native_transfer.mjs";

const jsonReq=(path,body,auth)=>new Request("https://postlain.com/api/native/"+path,{method:"POST",
 headers:{"content-type":"application/json",...(auth?{authorization:"Bearer "+auth}:{})},body:JSON.stringify(body)});

class IdentityDb{
 constructor(nonce,device){this.nonce=nonce;this.device=device;this.sessions=[];this.user={id:"u1",username:null};}
 prepare(sql){const db=this;return{bind(...a){return{
  async first(){
   if(sql.startsWith("DELETE FROM native_nonces")){
    if(db.nonce&&a[0]===db.nonce){db.nonce=null;return{device_hash:db.device,platform:"android"};}return null;
   }
   if(sql.startsWith("SELECT id,username FROM users"))return db.user;
   if(sql.startsWith("SELECT device_hash FROM devices"))return null;
   return null;
  },
  async run(){
   if(sql.startsWith("INSERT INTO users"))return{meta:{changes:1}};
   if(sql.startsWith("INSERT INTO devices"))return{meta:{changes:1}};
   if(sql.startsWith("INSERT INTO native_sessions")){db.sessions.push(a);return{meta:{changes:1}};}
   return{meta:{changes:0}};
  }
 };}};}
}
async function sha256b64url(s){const d=new Uint8Array(await crypto.subtle.digest("SHA-256",new TextEncoder().encode(s)));return Buffer.from(d).toString("base64url");}
{
 const nonce="N".repeat(32),device="a".repeat(64),db=new IdentityDb(await sha256b64url(nonce),device);
 const env={POSTLAIN_ID_DB:db,POSTLAIN_NATIVE_GOOGLE_CLIENT_ID:"client.apps.googleusercontent.com"};
 const verifier=async(_token,expected,aud)=>{assert.equal(expected,nonce);assert.equal(aud,env.POSTLAIN_NATIVE_GOOGLE_CLIENT_ID);return{googleSub:"1234567890",email:"x@example.com"};};
 let r=await exchangeGoogleIdToken({request:jsonReq("login",{device_hash:device,platform:"android",nonce,id_token:"x.y.z"}),env,verifyGoogleFn:verifier});
 assert.equal(r.status,200,"first nonce use must succeed");
 r=await exchangeGoogleIdToken({request:jsonReq("login",{device_hash:device,platform:"android",nonce,id_token:"x.y.z"}),env,verifyGoogleFn:verifier});
 assert.equal(r.status,401,"nonce replay must fail");
}
{
 const pair=await crypto.subtle.generateKey({name:"RSASSA-PKCS1-v1_5",modulusLength:2048,publicExponent:new Uint8Array([1,0,1]),hash:"SHA-256"},true,["sign","verify"]);
 const jwk=await crypto.subtle.exportKey("jwk",pair.publicKey);jwk.kid="k1";jwk.use="sig";jwk.alg="RS256";
 const enc=o=>Buffer.from(JSON.stringify(o)).toString("base64url"),now=Math.floor(Date.now()/1000),nonce="Q".repeat(32);
 const header=enc({alg:"RS256",kid:"k1"}),payload=enc({iss:"https://accounts.google.com",aud:"wrong.apps.googleusercontent.com",nonce,exp:now+300,iat:now,sub:"1234567890",email_verified:true,email:"x@example.com"});
 const input=header+"."+payload,sig=Buffer.from(await crypto.subtle.sign("RSASSA-PKCS1-v1_5",pair.privateKey,new TextEncoder().encode(input))).toString("base64url");
 const fetcher=async()=>new Response(JSON.stringify({keys:[jwk]}),{status:200,headers:{"content-type":"application/json"}});
 await assert.rejects(()=>verifyGoogle(input+"."+sig,nonce,"expected.apps.googleusercontent.com",fetcher),/jwt_claims/);
}
class TransferDb{
 constructor(){this.transfer={user_id:"u1",from_device_hash:"1".repeat(64),to_device_hash:"2".repeat(64),platform:"android",used:false};this.device=this.transfer.from_device_hash;this.revoked=false;}
 prepare(sql){const db=this;return{bind(...a){return{
  async first(){
   if(sql.startsWith("UPDATE native_device_transfers")){
    if(db.transfer.used||a[2]!==db.transfer.to_device_hash||a[3]!==db.transfer.platform)return null;
    db.transfer.used=true;return{user_id:"u1",from_device_hash:db.transfer.from_device_hash};
   }
   if(sql.startsWith("UPDATE devices")){
    if(db.device!==a[4])return null;db.device=a[0];return{device_hash:db.device};
   }
   return null;
  },
  async run(){if(sql.startsWith("UPDATE native_sessions"))db.revoked=true;return{meta:{changes:1}};}
 };}};}
}
{
 const token="T".repeat(32),target="2".repeat(64),db=new TransferDb(),env={POSTLAIN_ID_DB:db,POSTLAIN_NATIVE_GOOGLE_CLIENT_ID:"client.apps.googleusercontent.com"};
 let r=await completeDeviceTransfer({request:jsonReq("transfer/complete",{transfer_token:token,device_hash:"3".repeat(64),platform:"android"}),env});
 assert.equal(r.status,401,"wrong transfer target must fail");
 r=await completeDeviceTransfer({request:jsonReq("transfer/complete",{transfer_token:token,device_hash:target,platform:"android"}),env});
 assert.equal(r.status,200);assert.equal(db.device,target);assert.equal(db.revoked,true);
 r=await completeDeviceTransfer({request:jsonReq("transfer/complete",{transfer_token:token,device_hash:target,platform:"android"}),env});
 assert.equal(r.status,401,"transfer replay must fail");
}
{
 const token="C".repeat(32),target="2".repeat(64),db=new TransferDb(),env={POSTLAIN_ID_DB:db,POSTLAIN_NATIVE_GOOGLE_CLIENT_ID:"client.apps.googleusercontent.com"};
 db.device="9".repeat(64); // Old binding changed after token issuance: stale/concurrent transfer.
 const r=await completeDeviceTransfer({request:jsonReq("transfer/complete",{transfer_token:token,device_hash:target,platform:"android"}),env});
 assert.equal(r.status,409,"stale concurrent transfer must conflict");assert.equal(db.revoked,false,"conflict must not revoke live sessions");
}
console.log("native identity adversarial contracts: PASS");
