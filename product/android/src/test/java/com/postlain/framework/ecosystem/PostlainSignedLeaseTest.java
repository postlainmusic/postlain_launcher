package com.postlain.framework.ecosystem;
import static org.junit.Assert.*;
import org.junit.Test;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.util.Base64;
public final class PostlainSignedLeaseTest {
 private static final String DEVICE="a".repeat(64),SUBJECT="user-1",KID="k1";
 private static String enc(byte[] b){return Base64.getUrlEncoder().withoutPadding().encodeToString(b);}
 private static String signed(KeyPair kp,long now,long exp,String device,String tier)throws Exception{
  String h=enc(new JSONObject().put("alg","EdDSA").put("typ","JWT").put("kid",KID).toString().getBytes(StandardCharsets.UTF_8));
  String p=enc(new JSONObject().put("iss","https://postlain.com").put("aud","postlain-native").put("sub",SUBJECT).put("device",device).put("platform","android").put("tier",tier).put("scope",0).put("rev",1).put("iat",now).put("nbf",now).put("exp",exp).put("jti","j".repeat(32)).toString().getBytes(StandardCharsets.UTF_8));
  Signature s=Signature.getInstance("Ed25519");s.initSign(kp.getPrivate());s.update((h+"."+p).getBytes(StandardCharsets.US_ASCII));return h+"."+p+"."+enc(s.sign());
 }
 private static KeyPair pair()throws Exception{return KeyPairGenerator.getInstance("Ed25519").generateKeyPair();}
 @Test public void validLeaseAccepted()throws Exception{long n=1_900_000_000L;KeyPair k=pair();assertEquals("pro",PostlainSignedLease.verify(signed(k,n,n+3600,DEVICE,"pro"),k.getPublic().getEncoded(),KID,SUBJECT,DEVICE,"android",n).tier);}
 @Test(expected=SecurityException.class) public void wrongDeviceRejected()throws Exception{long n=1_900_000_000L;KeyPair k=pair();PostlainSignedLease.verify(signed(k,n,n+3600,"b".repeat(64),"pro"),k.getPublic().getEncoded(),KID,SUBJECT,DEVICE,"android",n);}
 @Test(expected=SecurityException.class) public void expiredRejected()throws Exception{long n=1_900_000_000L;KeyPair k=pair();PostlainSignedLease.verify(signed(k,n-100,n-1,DEVICE,"pro"),k.getPublic().getEncoded(),KID,SUBJECT,DEVICE,"android",n);}
 @Test(expected=SecurityException.class) public void overDurationRejected()throws Exception{long n=1_900_000_000L;KeyPair k=pair();PostlainSignedLease.verify(signed(k,n,n+2592001,DEVICE,"pro"),k.getPublic().getEncoded(),KID,SUBJECT,DEVICE,"android",n);}
 @Test(expected=SecurityException.class) public void forgedSignatureRejected()throws Exception{long n=1_900_000_000L;KeyPair signer=pair(),trusted=pair();PostlainSignedLease.verify(signed(signer,n,n+3600,DEVICE,"pro"),trusted.getPublic().getEncoded(),KID,SUBJECT,DEVICE,"android",n);}
}
