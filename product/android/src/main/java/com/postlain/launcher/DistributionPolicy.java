package com.postlain.launcher;
/** Mirrors fail-closed owner/capability rules of Framework Ecosystem Distribution. */
final class DistributionPolicy {
 static final long STARTUP_REQUIRES_FOUNDATION_142=1L<<62;
 static boolean startupHostCompatible(long capabilities,long hostRelease){
  return capabilities==0||(capabilities==STARTUP_REQUIRES_FOUNDATION_142&&hostRelease>=142);
 }
 static boolean allows(int kind,String issuer,long capabilities,long protectedBrandId,long allowedCapabilities,long expectedBrandId){
  if(kind<0||kind>2||issuer==null||issuer.isEmpty()||capabilities<0||protectedBrandId<0||allowedCapabilities<0||expectedBrandId<0)return false;
  if((capabilities&~allowedCapabilities)!=0)return false;
  // Theme is owner-only. A zero brand means theme trust has not been provisioned yet.
  if(kind==0)return "postlain".equals(issuer)&&expectedBrandId>0&&protectedBrandId==expectedBrandId;
  return true;
 }
 private DistributionPolicy(){}
}
