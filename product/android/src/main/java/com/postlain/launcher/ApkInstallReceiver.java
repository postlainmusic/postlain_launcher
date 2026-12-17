package com.postlain.launcher;
import android.content.*;
import android.content.pm.PackageInstaller;
import android.widget.Toast;
public final class ApkInstallReceiver extends BroadcastReceiver {
 @Override public void onReceive(Context c,Intent i){
  if(!ApkUpdater.ACTION_RESULT.equals(i.getAction()))return;
  int status=i.getIntExtra(PackageInstaller.EXTRA_STATUS,PackageInstaller.STATUS_FAILURE);
  if(status==PackageInstaller.STATUS_PENDING_USER_ACTION){
   Intent confirm=i.getParcelableExtra(Intent.EXTRA_INTENT);
   if(confirm!=null){confirm.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);try{c.startActivity(confirm);}catch(RuntimeException denied){Toast.makeText(c,"Reopen POSTLAIN to retry the update",Toast.LENGTH_LONG).show();}}return;
  }
  Toast.makeText(c,status==PackageInstaller.STATUS_SUCCESS?"POSTLAIN updated":"POSTLAIN update failed",Toast.LENGTH_LONG).show();
 }
}
