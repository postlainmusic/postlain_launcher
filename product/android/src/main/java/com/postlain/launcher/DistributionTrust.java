package com.postlain.launcher;
/** Compatibility facade. ReleaseCatalogTrust is the single Android distribution trust anchor. */
final class DistributionTrust {
 static boolean verify(byte[] canonical,byte[] signature){
  try{return ReleaseCatalogTrust.verify(canonical,signature);}
  catch(Exception ignored){return false;}
 }
 private DistributionTrust(){}
}
