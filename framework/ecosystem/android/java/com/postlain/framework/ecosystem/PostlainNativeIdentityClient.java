package com.postlain.framework.ecosystem;

import android.app.Activity;
import android.os.SystemClock;
import com.postlain.framework.PostlainSecureStore;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.Arrays;
import java.util.Locale;
import java.util.concurrent.Executor;
import javax.net.ssl.HttpsURLConnection;

/** Host-initiated Android POSTLAIN ID. No background workers or credentials. */
public final class PostlainNativeIdentityClient {
  public interface Result { void success(String subject);void error(String reason); }
  private static final String ROOT="https://postlain.com/api/native/";
  private final Activity host;
  private final Executor worker,callbackExecutor;
  private final PostlainSecureStore store;
  private volatile String verifiedAvatarUri="";
  public interface AvatarResult { void complete(android.graphics.Bitmap bitmap); }
  public PostlainNativeIdentityClient(Activity activity,Executor io,Executor callbacks){
    if(activity==null||io==null||callbacks==null)throw new IllegalArgumentException();
    host=activity;worker=io;callbackExecutor=callbacks;
    store=new PostlainSecureStore(activity);
  }
  public String deviceHash() throws Exception {
    byte[] saved=store.read("postlain_device_hash");
    if(saved!=null){
      String hash=new String(saved,StandardCharsets.US_ASCII);
      if(!hash.matches("[a-f0-9]{64}"))throw new SecurityException("Bad identity");
      return hash;
    }
    byte[] seed=new byte[32];new SecureRandom().nextBytes(seed);
    byte[] hash=MessageDigest.getInstance("SHA-256").digest(seed);
    Arrays.fill(seed,(byte)0);
    StringBuilder str=new StringBuilder(64);
    for(byte b:hash)str.append(String.format(Locale.ROOT,"%02x",b&255));
    String identity=str.toString();
    store.write("postlain_device_hash",identity.getBytes(StandardCharsets.US_ASCII));
    return identity;
  }
  private static final class DeviceTransferRequired extends Exception {}
  private static JSONObject call(String route,JSONObject data,String bearer) throws Exception {
    if(!route.matches("[a-z/]+"))throw new SecurityException("Bad path");
    URL url=new URL(ROOT+route);
    if(!"https".equals(url.getProtocol())||!"postlain.com".equals(url.getHost())||
       url.getPort()!=-1)throw new SecurityException("Untrusted host");
    HttpsURLConnection connection=(HttpsURLConnection)url.openConnection();
    connection.setInstanceFollowRedirects(false);
    connection.setConnectTimeout(8000);connection.setReadTimeout(8000);
    connection.setUseCaches(false);
    connection.setRequestProperty("Accept","application/json");
    if(bearer!=null){
      if(!bearer.matches("[A-Za-z0-9_-]{32,128}"))throw new SecurityException("Bad bearer");
      connection.setRequestProperty("Authorization","Bearer "+bearer);
    }
    try{
      if(data!=null){
        byte[] encoded=data.toString().getBytes(StandardCharsets.UTF_8);
        if(encoded.length>18000)throw new IllegalArgumentException("Body oversized");
        connection.setRequestMethod("POST");
        connection.setDoOutput(true);
        connection.setRequestProperty("Content-Type","application/json; charset=utf-8");
        connection.setFixedLengthStreamingMode(encoded.length);
        try(OutputStream os=connection.getOutputStream()){os.write(encoded);}
        Arrays.fill(encoded,(byte)0);
      }else connection.setRequestMethod("GET");
      int status=connection.getResponseCode();
      if(status==409&&"login".equals(route))throw new DeviceTransferRequired();
      if(status<200||status>=300)throw new SecurityException("POSTLAIN HTTP "+status);
      if(connection.getContentType()==null||
         !connection.getContentType().toLowerCase(Locale.ROOT).startsWith("application/json"))
        throw new SecurityException("Bad response type");
      try(InputStream in=connection.getInputStream();
          ByteArrayOutputStream out=new ByteArrayOutputStream()){
        byte[] buffer=new byte[1024];int count;
        while((count=in.read(buffer))!=-1){
          if(out.size()+count>32768)throw new SecurityException("Response oversized");
          out.write(buffer,0,count);
        }
        return new JSONObject(out.toString("UTF-8"));
      }
    }finally{connection.disconnect();}
  }
  public void signIn(Result callbacks){
    if(callbacks==null)throw new IllegalArgumentException();
    verifiedAvatarUri="";
    worker.execute(()->{
      try{
        String device=deviceHash();
        JSONObject challenge=call("challenge",
           new JSONObject().put("platform","android").put("device_hash",device),null);
        String nonce=challenge.getString("nonce");
        String clientId=challenge.getString("google_client_id");
        if(!nonce.matches("[A-Za-z0-9_-]{32,128}")||
           !clientId.endsWith(".apps.googleusercontent.com"))
          throw new SecurityException("Challenge");
        callbackExecutor.execute(()->PostlainGoogleSignIn.begin(
          host,clientId,nonce,callbackExecutor,
          (idToken,avatarUri,result)->worker.execute(()->{
            try{
              JSONObject exchange=call("login",
                new JSONObject().put("nonce",nonce).put("platform","android")
                  .put("device_hash",device).put("id_token",idToken),null);
              String token=exchange.getString("access_token");
              String subject=exchange.getString("subject");
              if(!token.matches("[A-Za-z0-9_-]{32,128}")||
                 subject.isEmpty()||subject.length()>96)throw new SecurityException("Session");
              // An interrupted username step must not unlock a subsequent cold start.
              store.write("postlain_profile_pending",subject.getBytes(StandardCharsets.UTF_8));
              store.write("postlain_native_bearer",token.getBytes(StandardCharsets.US_ASCII));
              store.write("postlain_native_subject",subject.getBytes(StandardCharsets.UTF_8));
              verifiedAvatarUri=avatarUri;
              result.success(subject);
            }catch(DeviceTransferRequired conflict){result.error(8);}
            catch(Exception ignored){result.error(4);}
          }),
          new PostlainGoogleSignIn.Result(){
            public void success(String subject){
              callbackExecutor.execute(()->callbacks.success(subject));
            }
            public void error(int code){
              callbackExecutor.execute(()->callbacks.error("sign_in_failed_"+code));
            }
          }));
      }catch(Exception ignored){
        callbackExecutor.execute(()->callbacks.error("native_backend_unavailable"));
      }
    });
  }
  /** Optional image from the Google credential associated with the verified session.
   * No bearer or ID token is sent to the image host. Failures never block sign-in. */
  public void startupAvatar(AvatarResult callback){
    final String uri=verifiedAvatarUri;
    worker.execute(()->{
      android.graphics.Bitmap bitmap=null;
      HttpsURLConnection c=null;
      try {
        URL url=new URL(uri);
        String host=url.getHost().toLowerCase(Locale.ROOT);
        if(!"https".equals(url.getProtocol())||url.getUserInfo()!=null||url.getPort()!=-1||
           !(host.equals("googleusercontent.com")||host.endsWith(".googleusercontent.com")))throw new SecurityException("avatar host");
        c=(HttpsURLConnection)url.openConnection();c.setInstanceFollowRedirects(false);
        c.setConnectTimeout(2500);c.setReadTimeout(2500);c.setUseCaches(false);
        if(c.getResponseCode()!=200||c.getContentType()==null||!c.getContentType().startsWith("image/"))throw new SecurityException("avatar response");
        try(InputStream in=c.getInputStream();ByteArrayOutputStream out=new ByteArrayOutputStream()){
          byte[] b=new byte[8192];int n;
          while((n=in.read(b))!=-1){if(out.size()+n>524288)throw new SecurityException("avatar size");out.write(b,0,n);}
          byte[] data=out.toByteArray();
          android.graphics.BitmapFactory.Options opts=new android.graphics.BitmapFactory.Options();
          opts.inJustDecodeBounds=true;android.graphics.BitmapFactory.decodeByteArray(data,0,data.length,opts);
          if(opts.outWidth<1||opts.outHeight<1||opts.outWidth>4096||opts.outHeight>4096)throw new SecurityException("avatar dimensions");
          opts.inSampleSize=1;
          while(Math.max(opts.outWidth,opts.outHeight)/opts.inSampleSize>256)opts.inSampleSize*=2;
          opts.inJustDecodeBounds=false;bitmap=android.graphics.BitmapFactory.decodeByteArray(data,0,data.length,opts);
        }
      }catch(Exception ignored){}finally{if(c!=null)c.disconnect();}
      final android.graphics.Bitmap output=bitmap;
      callbackExecutor.execute(()->callback.complete(output));
    });
  }
  public void contacts(String subject,String action,String value,Result callback) {
    worker.execute(()->{
      try {
        if(!subject.equals(new String(store.read("postlain_native_subject"),StandardCharsets.UTF_8)))
          throw new SecurityException("Account changed");
        JSONObject data=null;
        if(!"list".equals(action)){
          data=new JSONObject().put("action",action);
          if("accept".equals(action))data.put("code",value);
          else if("remove".equals(action))data.put("username",value);
          else if(!"invite".equals(action)&&!"cancel".equals(action))throw new IllegalArgumentException();
        }
        String response=call("contacts",data,currentBearer()).toString();
        callbackExecutor.execute(()->callback.success(response));
      } catch(Exception error) {
        String reason="POSTLAIN HTTP 409".equals(error.getMessage())?"unavailable":"offline";
        callbackExecutor.execute(()->callback.error(reason));
      }
    });
  }
  public void profile(Result callback) {
    if(callback==null)throw new IllegalArgumentException();
    worker.execute(()->{
      try {
        JSONObject response=call("profile",null,currentBearer());
        if(!response.getString("subject").equals(new String(store.read("postlain_native_subject"),StandardCharsets.UTF_8)))throw new SecurityException("Profile subject");
        String username=response.isNull("username")?"":response.optString("username","");
        if(!username.isEmpty()){
          if(!username.matches("[A-Za-z0-9_]{3,24}"))throw new SecurityException("Profile");
          finishProfile(username);
        }
        callbackExecutor.execute(()->callback.success(username));
      } catch(Exception ignored) {
        callbackExecutor.execute(()->callback.error("profile_failed"));
      }
    });
  }
  public void enrollUsername(String username,Result callback) {
    if(callback==null||username==null)throw new IllegalArgumentException();
    final String normalized=username.trim();
    if(!normalized.matches("[A-Za-z0-9_]{3,24}")){
      callbackExecutor.execute(()->callback.error("invalid_username"));return;
    }
    worker.execute(()->{
      try {
        JSONObject response=call("username",new JSONObject().put("username",normalized),currentBearer());
        String accepted=response.getString("username");
        if(!normalized.equals(accepted)||!response.optBoolean("immutable",false))
          throw new SecurityException("Username");
        finishProfile(accepted);
        callbackExecutor.execute(()->callback.success(accepted));
      } catch(Exception ignored) {
        callbackExecutor.execute(()->callback.error("username_unavailable"));
      }
    });
  }

  private long trustedNowSeconds() throws Exception {
    final long tolerance=300L;
    long wall=System.currentTimeMillis()/1000L;
    long elapsed=SystemClock.elapsedRealtime()/1000L;
    byte[] saved=store.read("postlain_trusted_clock");
    if(saved==null)return wall;
    String[] parts=new String(saved,StandardCharsets.US_ASCII).split(":",-1);
    if(parts.length!=3)throw new SecurityException("Corrupt trusted clock");
    long trustedWall=Long.parseLong(parts[0]),trustedElapsed=Long.parseLong(parts[1]),trustedBoot=Long.parseLong(parts[2]);
    if(trustedWall<=0||trustedElapsed<0||trustedBoot<=0)throw new SecurityException("Corrupt trusted clock");
    return PostlainTrustedClockPolicy.validate(wall,elapsed,trustedWall,trustedElapsed,trustedBoot,tolerance);
  }
  private static String revisionKey(String subject)throws Exception{
    byte[] digest=MessageDigest.getInstance("SHA-256").digest(subject.getBytes(StandardCharsets.UTF_8));
    StringBuilder out=new StringBuilder("rev.");
    for(int i=0;i<16;i++)out.append(String.format(Locale.ROOT,"%02x",digest[i]&255));
    return out.toString();
  }
  private void commitTrustedLease(PostlainSignedLease.Claims claims,long observedNow) throws Exception {
    String revKey=revisionKey(claims.subject);
    byte[] revisionBytes=store.read(revKey);
    if(revisionBytes!=null){
      long previous=Long.parseLong(new String(revisionBytes,StandardCharsets.US_ASCII));
      if(claims.revision<previous)throw new SecurityException("Entitlement revision rollback");
    }
    long elapsed=SystemClock.elapsedRealtime()/1000L;
    long anchorWall=observedNow;
    byte[] clockBytes=store.read("postlain_trusted_clock");
    if(clockBytes!=null){
      String[] clock=new String(clockBytes,StandardCharsets.US_ASCII).split(":",-1);
      if(clock.length!=3)throw new SecurityException("Corrupt trusted clock");
      anchorWall=Math.max(anchorWall,Long.parseLong(clock[0]));
    }
    long bootEpoch=observedNow-elapsed;
    store.write("postlain_trusted_clock",(anchorWall+":"+elapsed+":"+bootEpoch).getBytes(StandardCharsets.US_ASCII));
    store.write(revKey,Long.toString(claims.revision).getBytes(StandardCharsets.US_ASCII));
  }

  public PostlainSignedLease.Claims verifiedLease(byte[] pinnedSpki,String kid)
      throws Exception {
    byte[] token=store.read("postlain_native_bearer");
    byte[] subject=store.read("postlain_native_subject");
    if(token==null||subject==null)throw new SecurityException("Not signed in");
    JSONObject lease=call("lease",null,new String(token,StandardCharsets.US_ASCII));
    String signed=lease.getString("lease");
    long trustedNow=trustedNowSeconds();
    PostlainSignedLease.Claims claims=PostlainSignedLease.verify(signed,pinnedSpki,kid,
      new String(subject,StandardCharsets.UTF_8),deviceHash(),"android",trustedNow);
    commitTrustedLease(claims,trustedNow);
    store.write("postlain_native_lease",signed.getBytes(StandardCharsets.US_ASCII));
    store.write("postlain_native_lease_kid",kid.getBytes(StandardCharsets.US_ASCII));
    return claims;
  }
  public PostlainSignedLease.Claims restoredLease(byte[] pinnedSpki,String kid)
      throws Exception {
    byte[] signed=store.read("postlain_native_lease");
    byte[] storedKid=store.read("postlain_native_lease_kid");
    byte[] subject=store.read("postlain_native_subject");
    if(signed==null||storedKid==null||subject==null)throw new SecurityException("No offline lease");
    if(!kid.equals(new String(storedKid,StandardCharsets.US_ASCII)))
      throw new SecurityException("Lease key rotated");
    long trustedNow=trustedNowSeconds();
    PostlainSignedLease.Claims claims=PostlainSignedLease.verify(
      new String(signed,StandardCharsets.US_ASCII),pinnedSpki,kid,
      new String(subject,StandardCharsets.UTF_8),deviceHash(),"android",trustedNow);
    commitTrustedLease(claims,trustedNow);
    return claims;
  }
  public void refreshLease(byte[] pinnedSpki,String kid,Result callback) {
    if(callback==null)throw new IllegalArgumentException();
    worker.execute(()->{
      try {
        PostlainSignedLease.Claims claims=verifiedLease(pinnedSpki,kid);
        callbackExecutor.execute(()->callback.success(claims.tier));
      } catch(Exception ignored) {
        callbackExecutor.execute(()->callback.error("lease_refresh_failed"));
      }
    });
  }
  public void beginDeviceTransfer(String targetDeviceHash,Result callback) {
    if(callback==null||targetDeviceHash==null||
       !targetDeviceHash.matches("[a-f0-9]{64}"))throw new IllegalArgumentException();
    worker.execute(()->{
      try {
        JSONObject response=call("transfer/start",new JSONObject()
          .put("platform","android").put("to_device_hash",targetDeviceHash),currentBearer());
        String token=response.getString("transfer_token");
        if(!token.matches("[A-Za-z0-9_-]{32,128}"))throw new SecurityException("Transfer");
        callbackExecutor.execute(()->callback.success(token));
      } catch(Exception ignored) {
        callbackExecutor.execute(()->callback.error("transfer_start_failed"));
      }
    });
  }
  public void completeDeviceTransfer(String transferToken,Result callback) {
    if(callback==null||transferToken==null||
       !transferToken.matches("[A-Za-z0-9_-]{32,128}"))throw new IllegalArgumentException();
    worker.execute(()->{
      try {
        JSONObject response=call("transfer/complete",new JSONObject()
          .put("platform","android").put("device_hash",deviceHash())
          .put("transfer_token",transferToken),null);
        if(!response.optBoolean("transferred",false))
          throw new SecurityException("Transfer rejected");
        clearLocalIdentity();
        callbackExecutor.execute(()->callback.success("device_transferred_reauthentication_required"));
      } catch(Exception ignored) {
        callbackExecutor.execute(()->callback.error("transfer_complete_failed"));
      }
    });
  }
  public void clearLocalIdentity() {
    store.delete("postlain_native_bearer");
    store.delete("postlain_native_subject");
    store.delete("postlain_display_profile");
    store.delete("postlain_profile_pending");
    store.delete("postlain_native_lease");
    store.delete("postlain_native_lease_kid");
  }
  public String[] localProfile() {
    try {
      if(!hasLocalIdentity())return null;
      String id=new String(store.read("postlain_native_subject"),StandardCharsets.UTF_8);
      byte[] saved=store.read("postlain_display_profile");
      JSONObject cached=saved==null?new JSONObject():new JSONObject(new String(saved,StandardCharsets.UTF_8));
      return new String[]{id,id.equals(cached.optString("id"))?cached.optString("name",""):""};
    }catch(Exception ignored){return null;}
  }
  private void finishProfile(String username) throws Exception {
    byte[] current=store.read("postlain_native_subject");
    if(current==null)throw new SecurityException("Missing subject");
    store.write("postlain_display_profile",new JSONObject().put("id",new String(current,StandardCharsets.UTF_8))
        .put("name",username).toString().getBytes(StandardCharsets.UTF_8));
    byte[] pending=store.read("postlain_profile_pending");
    if(pending==null)return;
    byte[] subject=store.read("postlain_native_subject");
    if(subject==null||!java.security.MessageDigest.isEqual(pending,subject)
        ||!store.delete("postlain_profile_pending"))throw new SecurityException("Profile mismatch");
  }

  public boolean hasLocalIdentity() {
    try {
      byte[] subject=store.read("postlain_native_subject");
      return subject!=null&&subject.length>0&&store.read("postlain_profile_pending")==null;
    } catch(Exception ignored) { return false; }
  }

  private String currentBearer() throws Exception {
    byte[] value=store.read("postlain_native_bearer");
    if(value==null)throw new SecurityException("Not authenticated");
    return new String(value,StandardCharsets.US_ASCII);
  }
  /** No provider SMS is requested until the user explicitly agrees. */
  public void startPhoneVerification(String phone,boolean consent,Result callback){
    if(callback==null)throw new IllegalArgumentException();
    if(!consent||phone==null||!phone.matches("\\+[1-9][0-9]{7,14}")){
      callbackExecutor.execute(()->callback.error("consent_or_phone_invalid"));return;
    }
    worker.execute(()->{
      try{
        JSONObject response=call("phone/start",new JSONObject()
          .put("phone",phone).put("explicit_consent",true),currentBearer());
        String challenge=response.getString("challenge_id");
        if(!challenge.matches("[A-Za-z0-9_-]{16,128}"))
          throw new SecurityException("Bad provider challenge");
        callbackExecutor.execute(()->callback.success(challenge));
      }catch(Exception ignored){
        callbackExecutor.execute(()->callback.error("phone_provider_unavailable"));
      }
    });
  }
  public void confirmPhoneVerification(String challenge,String otp,Result callback){
    if(callback==null)throw new IllegalArgumentException();
    if(challenge==null||!challenge.matches("[A-Za-z0-9_-]{16,128}")||
       otp==null||!otp.matches("[0-9]{4,10}")){
      callbackExecutor.execute(()->callback.error("invalid_phone_proof"));return;
    }
    worker.execute(()->{
      try{
        JSONObject response=call("phone/confirm",new JSONObject()
          .put("challenge_id",challenge).put("code",otp),currentBearer());
        if(!response.getBoolean("phone_verified"))
          throw new SecurityException("Phone unverified");
        callbackExecutor.execute(()->callback.success("phone_verified_by_backend"));
      }catch(Exception ignored){
        callbackExecutor.execute(()->callback.error("phone_verification_failed"));
      }
    });
  }
  /** Revoke server session when available; always clear local token. */
  public void signOut(Result callback){
    if(callback==null)throw new IllegalArgumentException();
    worker.execute(()->{
      boolean revoked=false;
      try{
        JSONObject response=call("logout",new JSONObject(),currentBearer());
        revoked=response.optBoolean("signed_out",false);
      }catch(Exception ignored){/* remote revocation requires later network retry */}
      finally{
        clearLocalIdentity();
      }
      final boolean serverRevoked=revoked;
      callbackExecutor.execute(()->callback.success(
        serverRevoked?"server_and_local_logout":"local_logout_only"));
    });
  }

}
