package com.postlain.launcher;

import android.Manifest;
import android.app.Activity;
import android.app.AlarmManager;
import android.app.AppOpsManager;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.PowerManager;
import android.provider.Settings;
import java.util.ArrayList;
import java.util.List;

/**
 * Central Android capability orchestrator.
 * It requests every user-grantable capability in POSTLAIN's declared envelope,
 * but never reports signature/privileged/system-only permissions as grantable.
 */
final class PostlainPermissionCenter {
  static final int RUNTIME_REQUEST=0x5041;
  static final int SPECIAL_REQUEST=0x5042;
  private final Activity activity;
  private int specialCursor;
  private final PermissionBootstrapPolicy policy=new PermissionBootstrapPolicy();
  PostlainPermissionCenter(Activity activity){this.activity=activity;}

  String[] missingRuntime(){
    ArrayList<String> p=new ArrayList<>();
    add(p,Manifest.permission.CAMERA);
    add(p,Manifest.permission.RECORD_AUDIO);
    if(Build.VERSION.SDK_INT>=33){
      add(p,Manifest.permission.POST_NOTIFICATIONS);
      add(p,Manifest.permission.READ_MEDIA_IMAGES);
      add(p,Manifest.permission.READ_MEDIA_VIDEO);
      add(p,Manifest.permission.READ_MEDIA_AUDIO);
      add(p,Manifest.permission.NEARBY_WIFI_DEVICES);
    } else add(p,Manifest.permission.READ_EXTERNAL_STORAGE);
    if(Build.VERSION.SDK_INT>=31){
      add(p,Manifest.permission.BLUETOOTH_SCAN);
      add(p,Manifest.permission.BLUETOOTH_CONNECT);
    }
    // Location is requested because deep device/network modules may need location-backed
    // radio discovery. Background location is deliberately separate and feature-gated.
    add(p,Manifest.permission.ACCESS_FINE_LOCATION);
    add(p,Manifest.permission.ACCESS_COARSE_LOCATION);
    return p.toArray(new String[0]);
  }
  private void add(List<String> out,String permission){
    if(activity.checkSelfPermission(permission)!=PackageManager.PERMISSION_GRANTED)out.add(permission);
  }
  boolean requestRuntime(){
    String[] missing=missingRuntime();
    if(missing.length==0)return false;
    policy.markRuntimePrompted();
    activity.requestPermissions(missing,RUNTIME_REQUEST);
    return true;
  }
  boolean runtimePrompted(){return policy.runtimePrompted();}
  boolean runtimeComplete(){return missingRuntime().length==0;}
  boolean needsUserRetry(){return policy.needsUserRetry(runtimeComplete(),complete());}
  void resetRuntimePrompt(){policy.reset();specialCursor=0;}

  boolean allFiles(){
    return Build.VERSION.SDK_INT<30||Environment.isExternalStorageManager();
  }
  boolean overlay(){
    return Build.VERSION.SDK_INT<23||Settings.canDrawOverlays(activity);
  }
  boolean installPackages(){
    return Build.VERSION.SDK_INT<26||activity.getPackageManager().canRequestPackageInstalls();
  }
  boolean usageAccess(){
    AppOpsManager ops=(AppOpsManager)activity.getSystemService(Context.APP_OPS_SERVICE);
    if(ops==null)return false;
    int mode=ops.checkOpNoThrow(AppOpsManager.OPSTR_GET_USAGE_STATS,
      android.os.Process.myUid(),activity.getPackageName());
    return mode==AppOpsManager.MODE_ALLOWED;
  }
  boolean exactAlarms(){
    if(Build.VERSION.SDK_INT<31)return true;
    AlarmManager am=(AlarmManager)activity.getSystemService(Context.ALARM_SERVICE);
    return am!=null&&am.canScheduleExactAlarms();
  }
  boolean batteryUnrestricted(){
    if(Build.VERSION.SDK_INT<23)return true;
    PowerManager pm=(PowerManager)activity.getSystemService(Context.POWER_SERVICE);
    return pm!=null&&pm.isIgnoringBatteryOptimizations(activity.getPackageName());
  }
  boolean writeSettings(){
    return Build.VERSION.SDK_INT<23||Settings.System.canWrite(activity);
  }
  boolean dndAccess(){
    if(Build.VERSION.SDK_INT<23)return true;
    android.app.NotificationManager nm=(android.app.NotificationManager)activity.getSystemService(Context.NOTIFICATION_SERVICE);
    return nm!=null&&nm.isNotificationPolicyAccessGranted();
  }
  boolean notificationAccess(){
    String enabled=Settings.Secure.getString(activity.getContentResolver(),"enabled_notification_listeners");
    return enabled!=null&&enabled.contains(activity.getPackageName());
  }

  /** Opens at most one special-access system surface. Call again after onResume. */
  boolean requestNextSpecial(){
    for(int n=0;n<9;n++){
      int which=(specialCursor++)%9;
      if(policy.specialAttempted(which))continue;
      Intent i=null;
      if(which==0&&!allFiles()&&Build.VERSION.SDK_INT>=30)
        i=new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,packageUri());
      else if(which==1&&!overlay()&&Build.VERSION.SDK_INT>=23)
        i=new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,packageUri());
      else if(which==2&&!installPackages()&&Build.VERSION.SDK_INT>=26)
        i=new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,packageUri());
      else if(which==3&&!batteryUnrestricted()&&Build.VERSION.SDK_INT>=23)
        i=new Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS,packageUri());
      else if(which==4&&!usageAccess())
        i=new Intent(Settings.ACTION_USAGE_ACCESS_SETTINGS);
      else if(which==5&&!exactAlarms()&&Build.VERSION.SDK_INT>=31)
        i=new Intent(Settings.ACTION_REQUEST_SCHEDULE_EXACT_ALARM,packageUri());
      else if(which==6&&!writeSettings()&&Build.VERSION.SDK_INT>=23)
        i=new Intent(Settings.ACTION_MANAGE_WRITE_SETTINGS,packageUri());
      else if(which==7&&!dndAccess()&&Build.VERSION.SDK_INT>=23)
        i=new Intent(Settings.ACTION_NOTIFICATION_POLICY_ACCESS_SETTINGS);
      else if(which==8&&!notificationAccess())
        i=new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS);
      if(i!=null){
        policy.markSpecialAttempted(which);
        try{activity.startActivityForResult(i,SPECIAL_REQUEST);return true;}
        catch(RuntimeException ignored){}
      }
    }
    return false;
  }

  boolean complete(){
    return missingRuntime().length==0&&allFiles()&&overlay()&&installPackages()
      &&batteryUnrestricted()&&usageAccess()&&exactAlarms()
      &&writeSettings()&&dndAccess()&&notificationAccess();
  }
  String status(){
    return "runtime="+(missingRuntime().length==0?"GRANTED":"MISSING("+missingRuntime().length+")")+
      ", all_files="+state(allFiles())+", overlay="+state(overlay())+
      ", install_packages="+state(installPackages())+", battery_unrestricted="+state(batteryUnrestricted())+
      ", usage_access="+state(usageAccess())+", exact_alarms="+state(exactAlarms())+
      ", write_settings="+state(writeSettings())+", dnd="+state(dndAccess())+
      ", notification_listener="+state(notificationAccess())+
      ", system_privileged=UNAVAILABLE_TO_NORMAL_APK";
  }
  private Uri packageUri(){return Uri.parse("package:"+activity.getPackageName());}
  private static String state(boolean v){return v?"GRANTED":"MISSING";}
}
