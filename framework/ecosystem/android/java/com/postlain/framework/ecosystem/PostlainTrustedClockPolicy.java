package com.postlain.framework.ecosystem;

/** Deterministic trusted-clock lower-bound policy shared by production and tests. */
final class PostlainTrustedClockPolicy {
 static long validate(long wall,long elapsed,long trustedWall,long trustedElapsed,long trustedBoot,long tolerance){
  if(wall<=0||elapsed<0||trustedWall<=0||trustedElapsed<0||trustedBoot<=0||tolerance<0)throw new SecurityException("Corrupt trusted clock");
  long bootEpoch=wall-elapsed;
  long floor=trustedWall;
  // trustedBoot is the persisted wall-minus-elapsed epoch. A large wall-clock
  // rollback changes bootEpoch, but elapsedRealtime still proves same boot
  // while it remains monotonic. Do not let wall tampering masquerade as reboot.
  boolean sameBoot=elapsed>=trustedElapsed&&Math.abs(bootEpoch-trustedBoot)<=tolerance;
  if(!sameBoot&&elapsed>=trustedElapsed){
   long projected=trustedWall+(elapsed-trustedElapsed);
   if(wall+tolerance<projected)throw new SecurityException("Clock rollback detected");
  }
  if(sameBoot)floor=trustedWall+(elapsed-trustedElapsed);
  if(wall+tolerance<floor)throw new SecurityException("Clock rollback detected");
  return wall;
 }
 private PostlainTrustedClockPolicy(){}
}
