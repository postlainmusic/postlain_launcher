package com.postlain.launcher;
import android.os.Environment;
import java.io.*;
import java.nio.channels.FileChannel;
final class LauncherdataStore {
 static final String ROOT="/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata";
 static boolean directAvailable(){return android.os.Build.VERSION.SDK_INT<30||Environment.isExternalStorageManager();}
 static File root(){return new File(ROOT);}
 static boolean ensureLayout(){
  if(!directAvailable())return false;
  String[] dirs={"Analyzer","Artwork","Backups","Cache","Cinema","Config","Drivers","Languages","Logs","Manifests","Media","Mods","Modules","Music","Profiles","Runtimes","Saves","Screenshots","Themes","Updates"};
  File r=root();if(!r.exists()&&!r.mkdirs())return false;
  for(String d:dirs){File f=new File(r,d);if(!f.exists()&&!f.mkdirs())return false;}return true;
 }
 static File stage(String id){return new File(new File(root(),"Updates"),id+".part");}
 static boolean promote(String directory,String id){
  if(!safe(directory)||!safe(id)||!ensureLayout())return false;
  File staged=stage(id),dir=new File(root(),directory),active=new File(dir,id),previous=new File(dir,".previous-"+id);
  if(!staged.isFile())return false;
  try{
   if(previous.exists()&&!previous.delete())return false;
   if(active.exists()&&!active.renameTo(previous))return false;
   if(!staged.renameTo(active)){if(previous.exists())previous.renameTo(active);return false;}
   syncDir(dir);return true;
  }catch(RuntimeException e){return false;}
 }
 static boolean rollback(String directory,String id){
  if(!safe(directory)||!safe(id))return false;File dir=new File(root(),directory),active=new File(dir,id),previous=new File(dir,".previous-"+id);if(!previous.exists())return false;
  File failed=new File(dir,".failed-"+id);if(failed.exists())failed.delete();if(active.exists()&&!active.renameTo(failed))return false;if(!previous.renameTo(active)){if(failed.exists())failed.renameTo(active);return false;}failed.delete();syncDir(dir);return true;
 }
 private static boolean safe(String s){return s!=null&&!s.isEmpty()&&!s.equals(".")&&!s.equals("..")&&s.indexOf('/')<0&&s.indexOf('\\')<0;}
 private static void syncDir(File d){try(FileInputStream in=new FileInputStream(d)){in.getFD().sync();}catch(Exception ignored){}}
 private LauncherdataStore(){}
}
