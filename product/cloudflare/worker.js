const DEFAULT_FLAGS=Object.freeze({
 overlay_ribbon_v2:false,
 media3_studio:false,
 continuity_lan:false,
 creator_android:false,
 sharing_revocable:false
});
export default {
  async fetch(request, env) {
    const url=new URL(request.url);
    if(request.method!=="GET")return new Response("Method Not Allowed",{status:405,headers:{Allow:"GET"}});
    if(url.pathname==="/v1/flags"){
      const result=await evaluateFlags(env,url);
      return new Response(JSON.stringify(result),{status:200,headers:{
        "content-type":"application/json; charset=utf-8",
        "cache-control":"no-store",
        "x-content-type-options":"nosniff"
      }});
    }
    if(url.pathname==="/v1/catalog"){
      const object=await env.POSTLAIN_DOWNLOADS.get("catalog/v1/catalog.json");
      if(!object)return new Response("Catalog unavailable",{status:404});
      return objectResponse(object,"application/json; charset=utf-8");
    }
    if(url.pathname.startsWith("/v1/artifacts/")){
      const key=decodeURIComponent(url.pathname.slice("/v1/artifacts/".length));
      if(!safeKey(key))return new Response("Bad artifact key",{status:400});
      const object=await env.POSTLAIN_DOWNLOADS.get("artifacts/"+key);
      if(!object)return new Response("Not Found",{status:404});
      return objectResponse(object,"application/octet-stream");
    }
    return new Response("Not Found",{status:404});
  }
};
async function evaluateFlags(env,url){
 const flagship=env?.FLAGSHIP;
 if(!flagship||typeof flagship.getBooleanValue!=="function"){
  return {flags:{...DEFAULT_FLAGS},source:"defaults"};
 }
 const context={};
 const targetingKey=url.searchParams.get("targetingKey");
 const platform=url.searchParams.get("platform");
 const version=url.searchParams.get("version");
 if(targetingKey)context.targetingKey=targetingKey.slice(0,128);
 if(platform)context.platform=platform.slice(0,32);
 if(version)context.version=version.slice(0,32);
 try{
  const flags={};
  for(const [key,fallback] of Object.entries(DEFAULT_FLAGS)){
   flags[key]=Boolean(await flagship.getBooleanValue(key,fallback,context));
  }
  return {flags,source:"flagship"};
 }catch(_){
  return {flags:{...DEFAULT_FLAGS},source:"defaults"};
 }
}
function safeKey(key){return key.length>0&&key.length<=512&&!key.startsWith("/")&&!key.includes("..")&&!key.includes("\\")&&!key.split("/").some(x=>!x);}
function objectResponse(object,type){
 const h=new Headers();object.writeHttpMetadata(h);h.set("content-type",type);h.set("etag",object.httpEtag);
 h.set("cache-control","public, max-age=300, stale-while-revalidate=60");h.set("x-content-type-options","nosniff");
 return new Response(object.body,{headers:h});
}
