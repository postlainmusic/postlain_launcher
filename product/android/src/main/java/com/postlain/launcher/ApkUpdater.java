package com.postlain.launcher;
import android.app.Activity;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import java.io.*;
final class ApkUpdater {
 static final String ACTION_RESULT="com.postlain.launcher.APK_INSTALL_RESULT";
 static boolean installVerified(Activity activity,File apk){
  if(activity==null||apk==null||!apk.isFile()||apk.length()<=0||!ApkUpdateVerifier.verify(activity,apk))return false;
  PackageInstaller installer=activity.getPackageManager().getPackageInstaller();PackageInstaller.Session session=null;
  try{
   PackageInstaller.SessionParams p=new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
   p.setAppPackageName(activity.getPackageName());
   int id=installer.createSession(p);session=installer.openSession(id);
   try(InputStream in=new BufferedInputStream(new FileInputStream(apk));OutputStream out=session.openWrite("postlain.apk",0,apk.length())){
    byte[] buf=new byte[64*1024];int n;while((n=in.read(buf))!=-1)out.write(buf,0,n);session.fsync(out);
   }
   Intent result=new Intent(activity,ApkInstallReceiver.class).setAction(ACTION_RESULT);
   PendingIntent pi=PendingIntent.getBroadcast(activity,id,result,PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_MUTABLE);
   session.commit(pi.getIntentSender());return true;
  }catch(Exception e){if(session!=null)try{session.abandon();}catch(Exception ignored){}return false;}
  finally{if(session!=null)session.close();}
 }
 private ApkUpdater(){}
}
