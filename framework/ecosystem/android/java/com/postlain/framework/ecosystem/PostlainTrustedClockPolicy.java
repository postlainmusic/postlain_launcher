package com.postlain.framework.ecosystem;

/** Deterministic trusted-clock lower-bound policy shared by production and tests. */
final class PostlainTrustedClockPolicy {
 static long validate(long wall,long elapsed,long trustedWall,long trustedElapsed,long trustedBoot,long tolerance){
  if(wall<=0||elapsed<0||trustedWall<=0||trustedElapsed<0||trustedBoot<=0||tolerance<0)throw new SecurityException("Corrupt trusted clock");
  long bootEpoch=wall-elapsed;
  long floor=trustedWall;
  if(Math.abs(bootEpoch-trustedBoot)<=tolerance&&elapsed>=trustedElapsed)floor=trustedWall+(elapsed-trustedElapsed);
  if(wall+tolerance<floor)throw new SecurityException("Clock rollback detected");
  return wall;
 }
 private PostlainTrustedClockPolicy(){}
}
