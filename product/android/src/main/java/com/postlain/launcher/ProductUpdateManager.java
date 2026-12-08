package com.postlain.launcher;

import android.app.Activity;
import android.content.pm.PackageInfo;
import android.os.Build;
import android.util.Base64;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.concurrent.Executor;

/** Checks the signed production catalog and hands an eligible APK to DistributionCoordinator. */
final class ProductUpdateManager {
 interface Listener { void complete(boolean updateAvailable,String reason); }
 private static final String PRODUCT_ID="postlain.apk";
 private final Activity activity;
 private final Executor worker,callbacks;
 private final DistributionCoordinator distribution;

 ProductUpdateManager(Activity activity,Executor worker,Executor callbacks,DistributionCoordinator distribution){
  this.activity=activity;this.worker=worker;this.callbacks=callbacks;this.distribution=distribution;
 }

 void checkAndInstall(boolean install,Listener listener){
  worker.execute(()->{
   try{
    long current=currentVersion();
    if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty())
      throw new SecurityException("production update trust unavailable");
    JSONArray catalog=new JSONArray(new String(DistributionCatalogClient.fetch(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,262144),StandardCharsets.UTF_8));
    JSONObject entry=null;
    for(int i=0;i<catalog.length();i++){
     JSONObject e=catalog.getJSONObject(i);
     if(PRODUCT_ID.equals(e.optString("id"))){if(entry!=null)throw new SecurityException("duplicate product update");entry=e;}
    }
    if(entry==null){finish(listener,false,"no product release");return;}
    long next=verifyReleaseEntry(entry,current,1L);
    if(next<=current){finish(listener,false,"up to date");return;}
    if(!install){finish(listener,true,"update "+next+" available");return;}
    distribution.install(PRODUCT_ID,current,1L,(ok,reason)->listener.complete(ok,ok?"installer started":reason));
   }catch(Exception ex){finish(listener,false,ex.getMessage()==null?"update check failed":ex.getMessage());}
  });
 }

 private long currentVersion()throws Exception{
  PackageInfo p=activity.getPackageManager().getPackageInfo(activity.getPackageName(),0);
  return Build.VERSION.SDK_INT>=28?p.getLongVersionCode():p.versionCode;
 }

 private static long verifyReleaseEntry(JSONObject e,long current,long abi)throws Exception{
  String[] required={"id","issuer","object_key","target_directory","version","byte_size","digest","sha256","minimum_abi","kind","channel","capabilities","protected_brand_id","signature"};
  if(e.length()!=required.length)throw new SecurityException("catalog schema");
  for(String k:required)if(!e.has(k))throw new SecurityException("catalog field");
  String id=e.getString("id"),issuer=e.getString("issuer"),key=e.getString("object_key"),dir=e.getString("target_directory");
  long version=e.getLong("version"),size=e.getLong("byte_size"),digest=e.getLong("digest"),minimumAbi=e.getLong("minimum_abi");
  long channel=e.getLong("channel"),capabilities=e.getLong("capabilities"),brand=e.getLong("protected_brand_id");
  int kind=e.getInt("kind");String sha=e.getString("sha256").toLowerCase(Locale.ROOT),signature=e.getString("signature");
  if(!PRODUCT_ID.equals(id)||!"postlain".equals(issuer)||version<=current||size<=0||digest<=0||minimumAbi>abi||kind!=2||
     channel<1||channel>3||capabilities!=0||brand!=0||sha.length()!=64||!sha.matches("[0-9a-f]{64}"))
    throw new SecurityException("release policy");
  StringBuilder o=new StringBuilder(640);o.append("POSTLAIN-CATALOG-ENTRY-V1\n");
  field(o,"id",id);field(o,"issuer",issuer);field(o,"object_key",key);field(o,"target_directory",dir);
  number(o,"version",version);number(o,"byte_size",size);number(o,"digest",digest);field(o,"sha256",sha);
  number(o,"minimum_abi",minimumAbi);number(o,"kind",kind);number(o,"channel",channel);number(o,"capabilities",capabilities);number(o,"protected_brand_id",brand);
  byte[] sig=Base64.decode(signature,Base64.NO_WRAP);
  if(sig.length!=64||!ReleaseCatalogTrust.verify(o.toString().getBytes(StandardCharsets.UTF_8),sig))throw new SecurityException("catalog signature");
  return version;
 }
 private static void field(StringBuilder o,String k,String v){o.append(k).append('=').append(v.getBytes(StandardCharsets.UTF_8).length).append(':').append(v).append('\n');}
 private static void number(StringBuilder o,String k,long v){o.append(k).append('=').append(v).append('\n');}
 private void finish(Listener l,boolean available,String reason){callbacks.execute(()->l.complete(available,reason));}
}
