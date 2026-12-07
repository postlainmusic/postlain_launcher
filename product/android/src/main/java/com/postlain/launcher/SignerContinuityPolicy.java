package com.postlain.launcher;
import java.security.MessageDigest;

/** Pure policy for Android signing lineage continuity. */
final class SignerContinuityPolicy {
 static boolean compatible(byte[][] installed,boolean installedMultiple,byte[][] candidate,boolean candidateMultiple){
  if(installed==null||candidate==null||installed.length==0||candidate.length==0)return false;
  if(installedMultiple||candidateMultiple)return !installedMultiple&&!candidateMultiple?false:exactSet(installed,candidate);
  for(byte[] a:installed)for(byte[] b:candidate)if(a!=null&&b!=null&&MessageDigest.isEqual(a,b))return true;
  return false;
 }
 private static boolean exactSet(byte[][] a,byte[][] b){
  if(a.length!=b.length)return false;boolean[] used=new boolean[b.length];
  outer:for(byte[] x:a){if(x==null)return false;for(int i=0;i<b.length;i++)if(!used[i]&&b[i]!=null&&MessageDigest.isEqual(x,b[i])){used[i]=true;continue outer;}return false;}return true;
 }
 private SignerContinuityPolicy(){}
}
