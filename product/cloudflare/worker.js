export default {
  async fetch(request, env) {
    const url=new URL(request.url);
    if(request.method!=="GET")return new Response("Method Not Allowed",{status:405,headers:{Allow:"GET"}});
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
function safeKey(key){return key.length>0&&key.length<=512&&!key.startsWith("/")&&!key.includes("..")&&!key.includes("\\")&&!key.split("/").some(x=>!x);}
function objectResponse(object,type){
 const h=new Headers();object.writeHttpMetadata(h);h.set("content-type",type);h.set("etag",object.httpEtag);
 h.set("cache-control","public, max-age=300, stale-while-revalidate=60");h.set("x-content-type-options","nosniff");
 return new Response(object.body,{headers:h});
}
