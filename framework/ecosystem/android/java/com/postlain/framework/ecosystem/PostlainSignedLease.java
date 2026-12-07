package com.postlain.framework.ecosystem;

import java.util.Base64;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.security.KeyFactory;
import java.security.PublicKey;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;

/** Signed offline lease, Android 13+. Trust key must be pinned in signed APK. */
public final class PostlainSignedLease {
  private PostlainSignedLease() {}
  public static final class Claims {
    public final String subject,device,tier,platform;
    public final long expiresAt,revision,scope;
    Claims(String s,String d,String t,String p,long exp,long rev,long sc){
      subject=s;device=d;tier=t;platform=p;expiresAt=exp;revision=rev;scope=sc;
    }
  }
  private static byte[] base64url(String value) {
    if(value==null||value.length()>32768||
       !value.matches("[A-Za-z0-9_-]+"))throw new SecurityException("Invalid JWS");
    try{return Base64.getUrlDecoder().decode(value);}catch(IllegalArgumentException ex){throw new SecurityException("Invalid JWS",ex);}
  }
  private static long maximum(String tier){
    switch(tier){
      case "free":return 604800;
      case "plus":return 1296000;
      case "pro":return 2592000;
      case "elite":return 5184000;
      case "lifetime":return 31536000;
      default:throw new SecurityException("Unknown tier");
    }
  }
  public static Claims verify(String jws,byte[] pinnedSpki,String pinnedKid,
      String expectedSubject,String expectedDevice,String expectedPlatform,long now)
      throws Exception {
    if(jws==null||jws.length()>32768||
       pinnedSpki==null||pinnedSpki.length<40||pinnedKid==null||
       expectedSubject==null||expectedSubject.isEmpty()||
       expectedDevice==null||!expectedDevice.matches("[a-f0-9]{64}")||
       expectedPlatform==null||now<=0)
      throw new SecurityException("Missing trusted verification context");
    String[] parts=jws.split("\\.",-1);
    if(parts.length!=3)throw new SecurityException("Invalid JWS shape");
    JSONObject header=new JSONObject(new String(base64url(parts[0]),StandardCharsets.UTF_8));
    if(!"EdDSA".equals(header.optString("alg"))||
       !"JWT".equals(header.optString("typ"))||
       !pinnedKid.equals(header.optString("kid"))||
       header.has("crit")||header.has("jku")||header.has("jwk")||header.has("x5u"))
      throw new SecurityException("Untrusted JWS header");
    PublicKey key=KeyFactory.getInstance("Ed25519").generatePublic(
        new X509EncodedKeySpec(pinnedSpki));
    Signature signature=Signature.getInstance("Ed25519");
    signature.initVerify(key);
    signature.update((parts[0]+"."+parts[1]).getBytes(StandardCharsets.US_ASCII));
    if(!signature.verify(base64url(parts[2])))throw new SecurityException("Invalid signature");
    JSONObject claims=new JSONObject(new String(base64url(parts[1]),StandardCharsets.UTF_8));
    String tier=claims.getString("tier");
    long iat=claims.getLong("iat"),nbf=claims.getLong("nbf"),exp=claims.getLong("exp");
    long rev=claims.getLong("rev"),scope=claims.getLong("scope");
    if(!"https://postlain.com".equals(claims.getString("iss"))||
       !"postlain-native".equals(claims.getString("aud"))||
       !expectedSubject.equals(claims.getString("sub"))||
       !expectedDevice.equals(claims.getString("device"))||
       !expectedPlatform.equals(claims.getString("platform"))||
       !claims.has("jti")||claims.getString("jti").length()<32||
       iat<=0||iat>now+60||nbf>now||exp<=now||
       exp<=iat||exp-iat>maximum(tier)||rev<=0||scope<0)
      throw new SecurityException("Invalid signed entitlement");
    return new Claims(expectedSubject,expectedDevice,tier,expectedPlatform,exp,rev,scope);
  }
}
