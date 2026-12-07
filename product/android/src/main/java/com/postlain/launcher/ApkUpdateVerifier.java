package com.postlain.launcher;
import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.os.Build;
import java.io.File;
import java.security.MessageDigest;
import java.util.Arrays;

/** Verifies package identity, signer continuity and anti-downgrade before PackageInstaller. */
final class ApkUpdateVerifier {
 static boolean verify(Context context,File apk){
  if(context==null||apk==null||!apk.isFile()||apk.length()<=0)return false;
  try{
   PackageManager pm=context.getPackageManager();
   int flags=Build.VERSION.SDK_INT>=28?PackageManager.GET_SIGNING_CERTIFICATES:PackageManager.GET_SIGNATURES;
   PackageInfo candidate=pm.getPackageArchiveInfo(apk.getAbsolutePath(),flags);
   PackageInfo current=pm.getPackageInfo(context.getPackageName(),flags);
   if(candidate==null||current==null||!context.getPackageName().equals(candidate.packageName))return false;
   long next=Build.VERSION.SDK_INT>=28?candidate.getLongVersionCode():candidate.versionCode;
   long installed=Build.VERSION.SDK_INT>=28?current.getLongVersionCode():current.versionCode;
   if(next<=installed)return false;
   return sameSigner(current,candidate);
  }catch(Exception ignored){return false;}
 }
 private static boolean sameSigner(PackageInfo a,PackageInfo b)throws Exception{
  Signature[] left=signers(a),right=signers(b);
  if(left==null||right==null||left.length==0||left.length!=right.length)return false;
  byte[][] l=digests(left),r=digests(right);
  java.util.Comparator<byte[]> cmp=(x,y)->{
   for(int i=0;i<Math.min(x.length,y.length);i++){int d=(x[i]&255)-(y[i]&255);if(d!=0)return d;}
   return x.length-y.length;
  };
  Arrays.sort(l,cmp);Arrays.sort(r,cmp);
  for(int i=0;i<l.length;i++)if(!MessageDigest.isEqual(l[i],r[i]))return false;
  return true;
 }
 private static Signature[] signers(PackageInfo p){
  if(Build.VERSION.SDK_INT>=28){
   if(p.signingInfo==null)return null;
   return p.signingInfo.hasMultipleSigners()?p.signingInfo.getApkContentsSigners():p.signingInfo.getSigningCertificateHistory();
  }
  return p.signatures;
 }
 private static byte[][] digests(Signature[] signatures)throws Exception{
  byte[][] out=new byte[signatures.length][];MessageDigest md=MessageDigest.getInstance("SHA-256");
  for(int i=0;i<signatures.length;i++)out[i]=md.digest(signatures[i].toByteArray());
  return out;
 }
 private ApkUpdateVerifier(){}
}
