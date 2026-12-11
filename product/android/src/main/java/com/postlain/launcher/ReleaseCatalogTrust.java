package com.postlain.launcher;
import android.util.Base64;
import java.security.KeyFactory;
import java.security.PublicKey;
import java.security.Signature;
import java.security.NoSuchAlgorithmException;
import java.security.Provider;
import net.i2p.crypto.eddsa.EdDSASecurityProvider;
import java.security.spec.X509EncodedKeySpec;

/** Release catalog trust anchor. Production key is injected by signed release config. */
final class ReleaseCatalogTrust {
 private static final String KEY_ID=BuildConfig.POSTLAIN_CATALOG_KEY_ID;
 private static final String SPKI_B64=BuildConfig.POSTLAIN_CATALOG_PUBLIC_KEY;
 private static final String PREVIOUS_KEY_ID=BuildConfig.POSTLAIN_CATALOG_PREVIOUS_KEY_ID;
 private static final String PREVIOUS_SPKI_B64=BuildConfig.POSTLAIN_CATALOG_PREVIOUS_PUBLIC_KEY;
 private static boolean previousConfigured(){return PREVIOUS_KEY_ID!=null&&!PREVIOUS_KEY_ID.isEmpty()&&PREVIOUS_SPKI_B64!=null&&!PREVIOUS_SPKI_B64.isEmpty();}
 static boolean provisioned(){boolean current=KEY_ID!=null&&!KEY_ID.isEmpty()&&SPKI_B64!=null&&!SPKI_B64.isEmpty();boolean partial=(PREVIOUS_KEY_ID!=null&&!PREVIOUS_KEY_ID.isEmpty())!=(PREVIOUS_SPKI_B64!=null&&!PREVIOUS_SPKI_B64.isEmpty());return current&&!partial&&(!previousConfigured()||!KEY_ID.equals(PREVIOUS_KEY_ID));}
 static String keyId(){if(!provisioned())throw new SecurityException("catalog release key not provisioned");return KEY_ID;}
 static boolean verify(byte[] payload,byte[] signature)throws Exception{
  if(!provisioned()||payload==null||signature==null||signature.length!=64)throw new SecurityException("missing catalog trust context");
  if(verifyWith(SPKI_B64,payload,signature))return true;
  return previousConfigured()&&verifyWith(PREVIOUS_SPKI_B64,payload,signature);
 }
 private static final Provider BUNDLED_EDDSA=new EdDSASecurityProvider();
 private static boolean verifyWith(String encoded,byte[] payload,byte[] signature)throws Exception{
  byte[] spki=Base64.decode(encoded,Base64.NO_WRAP);
  X509EncodedKeySpec spec=new X509EncodedKeySpec(spki);
  try{
   KeyFactory factory=KeyFactory.getInstance("Ed25519");
   PublicKey key=factory.generatePublic(spec);
   Signature verifier=Signature.getInstance("Ed25519");
   verifier.initVerify(key);
   verifier.update(payload);
   return verifier.verify(signature);
  }catch(NoSuchAlgorithmException|java.security.InvalidKeyException unavailable){
   KeyFactory factory=KeyFactory.getInstance("EdDSA",BUNDLED_EDDSA);
   PublicKey key=factory.generatePublic(spec);
   Signature verifier=Signature.getInstance("NONEwithEdDSA",BUNDLED_EDDSA);
   verifier.initVerify(key);
   verifier.update(payload);
   return verifier.verify(signature);
  }
 }
 private ReleaseCatalogTrust(){}
}
