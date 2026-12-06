package com.postlain.launcher;
import android.util.Base64;
import java.security.*;
import java.security.spec.X509EncodedKeySpec;
final class DistributionTrust {
 // X.509 SubjectPublicKeyInfo, Ed25519. Replace only through an APK release signed by POSTLAIN.
 // Placeholder is deliberately invalid until the release public key is provisioned: verification fails closed.
 private static final String PINNED_ED25519_SPKI="";
 static boolean verify(byte[] canonical,byte[] signature){
  if(canonical==null||canonical.length==0||signature==null||signature.length!=64||PINNED_ED25519_SPKI.isEmpty())return false;
  try{
   byte[] der=Base64.decode(PINNED_ED25519_SPKI,Base64.DEFAULT);
   PublicKey key=KeyFactory.getInstance("Ed25519").generatePublic(new X509EncodedKeySpec(der));
   Signature v=Signature.getInstance("Ed25519");v.initVerify(key);v.update(canonical);return v.verify(signature);
  }catch(GeneralSecurityException|IllegalArgumentException e){return false;}
 }
 private DistributionTrust(){}
}
