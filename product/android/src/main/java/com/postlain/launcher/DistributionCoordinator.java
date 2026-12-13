package com.postlain.launcher;
import android.app.Activity;
import android.util.Base64;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Locale;
import java.util.concurrent.Executor;

/** End-to-end fail-closed Android distribution transaction. */
final class DistributionCoordinator {
 interface NativeTransaction {
  int begin(String id,String objectKey,String targetDirectory,long version,long size,long digest,long minimumAbi,int kind,long capabilities,String sha256,long platformAbi);
  int commit(String sha256,boolean activationOk);
  void abort();
 }
 interface Result { void complete(boolean ok,String reason); }
 private final Activity activity;private final Executor worker,callbacks;private final NativeTransaction nativeTransaction;
 DistributionCoordinator(Activity a,Executor w,Executor cb,NativeTransaction n){activity=a;worker=w;callbacks=cb;nativeTransaction=n;}
 void installBootstrapStartup(String artifactId,long expectedVersion,Result result){
  if(result==null||expectedVersion<=0||!StartupDelivery.isStartup(artifactId))throw new IllegalArgumentException();
  worker.execute(()->{
   try{
    if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty())throw new SecurityException("distribution trust not provisioned");
    JSONArray catalog=new JSONArray(new String(DistributionCatalogClient.fetch(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,262144),StandardCharsets.UTF_8));
    JSONObject entry=null;
    for(int i=0;i<catalog.length();i++){JSONObject e=catalog.getJSONObject(i);if(artifactId.equals(e.optString("id"))){if(entry!=null)throw new SecurityException("duplicate artifact");entry=e;}}
    if(entry==null)throw new SecurityException("startup artifact unavailable");
    Verified v=verifyEntry(entry,0,StartupDelivery.compatibility(artifactId,1));
    if(v.minimumAbi!=StartupDelivery.compatibility(v.id,1)||v.version!=expectedVersion||v.kind!=0||!"Modules".equals(v.targetDirectory))throw new SecurityException("startup catalog changed");
    DistributionDownloader.Result downloaded=DistributionDownloader.download(activity,BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,v.objectKey,v.id,v.size,true);
    if(!MessageDigest.isEqual(downloaded.sha256,hex(v.sha256)))throw new SecurityException("artifact SHA-256 mismatch");
    java.io.File packageStage=LauncherdataStore.privatePackageStage(activity,v.id);if(packageStage==null)throw new SecurityException("module package staging");
    java.io.File unpacked=ModulePackage.unpack(downloaded.file,packageStage,v.id,expandedBudget(v.size));
    JSONObject scene=ModulePackage.manifest(unpacked,256*1024);
    if(scene.getLong("version")!=v.version||scene.getInt("contract_version")!=1||!"postlain.startup.v1".equals(scene.getString("schema")))throw new SecurityException("startup contract");
    scene.getJSONObject("layout");JSONArray pages=scene.getJSONArray("sequence"),colors=scene.getJSONObject("background").getJSONArray("palette");
    if(pages.length()<1||pages.length()>32||colors.length()<2||colors.length()>16)throw new SecurityException("startup bounds");
    for(int i=0;i<pages.length();i++)pages.getJSONObject(i);for(int i=0;i<colors.length();i++)android.graphics.Color.parseColor(colors.getString(i));
    if(!LauncherdataStore.promotePrivatePackage(activity,v.id,unpacked))throw new SecurityException("startup activation failed");
    if(!LauncherdataStore.remember(activity,v.id,v.sha256)){LauncherdataStore.rollbackPrivate(activity,v.id);throw new java.io.IOException("asset receipt unavailable");}
    callbacks.execute(()->result.complete(true,"installed"));
   }catch(Exception ex){callbacks.execute(()->result.complete(false,ex.getMessage()==null?"startup bootstrap failed":ex.getMessage()));}
  });
 }
 void install(String artifactId,long currentVersion,long platformAbi,Result result){install(artifactId,currentVersion,platformAbi,0,result);}
 void install(String artifactId,long currentVersion,long platformAbi,long expected,Result result){
  if(result==null||artifactId==null||!artifactId.matches("[A-Za-z0-9_.-]{1,128}")||currentVersion<0||platformAbi<=0)throw new IllegalArgumentException();
  worker.execute(()->{
   boolean begun=false;
   try{
    if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty())throw new SecurityException("distribution trust not provisioned");
    JSONArray catalog=new JSONArray(new String(DistributionCatalogClient.fetch(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,262144),StandardCharsets.UTF_8));
    JSONObject entry=null;
    for(int i=0;i<catalog.length();i++){JSONObject e=catalog.getJSONObject(i);if(artifactId.equals(e.optString("id"))){if(entry!=null)throw new SecurityException("duplicate artifact");entry=e;}}
    if(entry==null)throw new SecurityException("artifact unavailable");
    long deliveryAbi=StartupDelivery.compatibility(artifactId,platformAbi);
    Verified v=verifyEntry(entry,currentVersion,deliveryAbi);
    if((v.kind==2)!=artifactId.equals("postlain.apk"))throw new SecurityException("artifact type mismatch");
    if(expected>0&&(v.version!=expected||v.kind==2))throw new SecurityException("catalog changed during discovery");
    if(nativeTransaction.begin(v.id,v.objectKey,v.targetDirectory,v.version,v.size,v.digest,v.minimumAbi,v.kind,v.capabilities,v.sha256,deliveryAbi)!=0)
      throw new SecurityException("native distribution rejected");
    begun=true;
    boolean privateModule=v.kind==0&&v.targetDirectory.equals("Modules");
    DistributionDownloader.Result downloaded=DistributionDownloader.download(activity,BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,v.objectKey,v.id,v.size,privateModule);
    if(!MessageDigest.isEqual(downloaded.sha256,hex(v.sha256)))throw new SecurityException("artifact SHA-256 mismatch");
    java.io.File unpacked=null;
    if(privateModule){
      java.io.File packageStage=LauncherdataStore.privatePackageStage(activity,v.id);if(packageStage==null)throw new SecurityException("module package staging");
      unpacked=ModulePackage.unpack(downloaded.file,packageStage,v.id,expandedBudget(v.size));
      org.json.JSONObject scene=ModulePackage.manifest(unpacked,256*1024);
      if(scene.getLong("version")!=v.version||scene.getInt("contract_version")!=1)throw new SecurityException("module contract");
      if(StartupDelivery.isStartup(v.id)){
        if(!"postlain.startup.v1".equals(scene.getString("schema")))throw new SecurityException("startup contract");
        scene.getJSONObject("layout");org.json.JSONArray pages=scene.getJSONArray("sequence"),colors=scene.getJSONObject("background").getJSONArray("palette");
        if(pages.length()<1||pages.length()>32||colors.length()<2||colors.length()>16)throw new SecurityException("startup bounds");
        for(int i=0;i<pages.length();i++)pages.getJSONObject(i);for(int i=0;i<colors.length();i++)android.graphics.Color.parseColor(colors.getString(i));
      }
    }
    boolean activated=v.kind==2?ApkUpdateVerifier.verify(activity,downloaded.file):privateModule?LauncherdataStore.promotePrivatePackage(activity,v.id,unpacked):LauncherdataStore.promote(v.targetDirectory,v.id);
    int nativeStatus=nativeTransaction.commit(v.sha256,activated);
    if(nativeStatus!=0){
      if(activated&&privateModule){if(!LauncherdataStore.rollbackPrivate(activity,v.id))throw new SecurityException("private rollback failed");}
      else if(activated&&v.kind!=2)LauncherdataStore.rollback(v.targetDirectory,v.id);
      throw new SecurityException("native distribution commit failed");
    }
    begun=false;
    if(v.kind==2&&!ApkUpdater.installVerified(activity,downloaded.file))throw new SecurityException("APK installer unavailable");
    if(privateModule&&!LauncherdataStore.remember(activity,v.id,v.sha256)){
      LauncherdataStore.rollbackPrivate(activity,v.id);
      throw new java.io.IOException("asset receipt unavailable");
    }
    callbacks.execute(()->result.complete(true,"installed"));
   }catch(Exception ex){if(begun)nativeTransaction.abort();callbacks.execute(()->result.complete(false,ex.getMessage()==null?"distribution failed":ex.getMessage()));}
  });
 }
 private static final class Verified{String id,objectKey,targetDirectory,sha256;long version,size,digest,minimumAbi,capabilities;int kind;}
 private static Verified verifyEntry(JSONObject e,long current,long abi)throws Exception{
  String[] required={"id","issuer","object_key","target_directory","version","byte_size","digest","sha256","minimum_abi","kind","channel","capabilities","protected_brand_id","signature"};
  if(e.length()!=required.length)throw new SecurityException("catalog schema");
  for(String k:required)if(!e.has(k))throw new SecurityException("catalog field");
  Verified v=new Verified();v.id=e.getString("id");v.objectKey=e.getString("object_key");v.targetDirectory=e.getString("target_directory");
  v.version=e.getLong("version");v.size=e.getLong("byte_size");v.sha256=e.getString("sha256").toLowerCase(Locale.ROOT);
  v.digest=e.getLong("digest");v.minimumAbi=e.getLong("minimum_abi");long channel=e.getLong("channel"),brand=e.getLong("protected_brand_id");
  v.capabilities=e.getLong("capabilities");v.kind=e.getInt("kind");
  String issuer=e.getString("issuer"),signature=e.getString("signature");
  if(!v.id.matches("[A-Za-z0-9_.-]{1,128}")||issuer.isEmpty()||v.version<=current||v.size<=0||v.digest<=0||
     v.sha256.length()!=64||!v.sha256.matches("[0-9a-f]{64}")||v.minimumAbi>abi||v.kind<0||v.kind>2||
     channel<1||channel>3||v.capabilities<0||brand<0)throw new SecurityException("catalog policy");
  if(StartupDelivery.CURRENT.equals(v.id)&&(v.minimumAbi!=StartupDelivery.DELIVERY_ABI||v.kind!=0||!"Modules".equals(v.targetDirectory)))throw new SecurityException("startup host compatibility");
  boolean startupOwnerArtifact=StartupDelivery.isStartup(v.id)&&v.kind==0&&"postlain".equals(issuer)&&brand==0&&v.capabilities==0;
  if(!startupOwnerArtifact&&!DistributionPolicy.allows(v.kind,issuer,v.capabilities,brand,BuildConfig.POSTLAIN_ALLOWED_MODULE_CAPABILITIES,BuildConfig.POSTLAIN_PROTECTED_BRAND_ID))
    throw new SecurityException("catalog authority policy");
  byte[] sig=Base64.decode(signature,Base64.NO_WRAP);
  if(sig.length!=64||!ReleaseCatalogTrust.verify(canonical(v,issuer,v.digest,v.minimumAbi,channel,brand),sig))throw new SecurityException("catalog signature");
  return v;
 }
 private static byte[] canonical(Verified v,String issuer,long digest,long abi,long channel,long brand){
  StringBuilder o=new StringBuilder(640);o.append("POSTLAIN-CATALOG-ENTRY-V1\n");
  field(o,"id",v.id);field(o,"issuer",issuer);field(o,"object_key",v.objectKey);field(o,"target_directory",v.targetDirectory);
  number(o,"version",v.version);number(o,"byte_size",v.size);number(o,"digest",digest);field(o,"sha256",v.sha256);
  number(o,"minimum_abi",abi);number(o,"kind",v.kind);number(o,"channel",channel);number(o,"capabilities",v.capabilities);number(o,"protected_brand_id",brand);
  return o.toString().getBytes(StandardCharsets.UTF_8);
 }
 private static void field(StringBuilder o,String k,String v){o.append(k).append('=').append(v.getBytes(StandardCharsets.UTF_8).length).append(':').append(v).append('\n');}
 private static void number(StringBuilder o,String k,long v){o.append(k).append('=').append(v).append('\n');}
 private static long expandedBudget(long compressed)throws SecurityException{
  if(compressed<=0)throw new SecurityException("package size");
  long scaled;try{scaled=Math.multiplyExact(compressed,16L);}catch(ArithmeticException overflow){scaled=Long.MAX_VALUE;}
  return Math.min(64L*1024L*1024L,Math.max(scaled,compressed));
 }
 private static byte[] hex(String s){byte[] out=new byte[32];for(int i=0;i<32;i++)out[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);return out;}
}
