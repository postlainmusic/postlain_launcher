package com.postlain.launcher;
import android.os.Environment;
import android.content.Context;
import java.io.*;
import java.nio.file.Files;
final class LauncherdataStore {
 static final String ROOT="/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata";
 static boolean directAvailable(){return android.os.Build.VERSION.SDK_INT<30||Environment.isExternalStorageManager();}
 static File root(){return new File(ROOT);}
 static File privateModules(Context context){return new File(context.getFilesDir(),"postlain/modules");}
 static File activePrivateModule(Context context,String id){if(!safe(id))return null;try{File dir=contained(privateModules(context),"Modules"),f=contained(dir,id);return f.isDirectory()&&!Files.isSymbolicLink(f.toPath())?f:null;}catch(IOException|RuntimeException e){return null;}}
 private static File contained(File parent,String name)throws IOException{
  if(!safe(name))throw new IOException("unsafe path");
  File canonicalParent=parent.getCanonicalFile(),child=new File(canonicalParent,name).getCanonicalFile();
  String prefix=canonicalParent.getPath()+File.separator;
  if(!child.getPath().startsWith(prefix)||Files.isSymbolicLink(child.toPath()))throw new IOException("path substitution");
  return child;
 }
 static boolean ensureLayout(){
  if(!directAvailable())return false;
  String[] dirs={"Analyzer","Artwork","Backups","Cache","Cinema","Config","Drivers","Languages","Logs","Manifests","Media","Mods","Modules","Music","Profiles","Runtimes","Saves","Screenshots","Themes","Updates"};
  try{
   File r=root().getCanonicalFile();
   if(!r.exists()&&!r.mkdirs())return false;
   if(Files.isSymbolicLink(r.toPath())||!r.isDirectory())return false;
   for(String d:dirs){File x=contained(r,d);if(x.exists()&&!x.isDirectory())return false;if(!x.exists()&&!x.mkdirs())return false;}return true;
  }catch(IOException|RuntimeException e){return false;}
 }
 static File privatePackageStage(Context context,String id){if(!safe(id))return null;try{File root=privateModules(context).getCanonicalFile(),updates=contained(root,"Updates"),packages=contained(updates,"packages");if(!root.exists()&&!root.mkdirs())return null;if(!updates.exists()&&!updates.mkdirs())return null;if(!packages.exists()&&!packages.mkdirs())return null;return packages;}catch(IOException|RuntimeException e){return null;}}
 static boolean promotePrivatePackage(Context context,String id,File unpacked){
  if(!safe(id)||unpacked==null)return false;try{File root=privateModules(context).getCanonicalFile(),activeDir=contained(root,"Modules");if(!activeDir.exists()&&!activeDir.mkdirs())return false;File source=unpacked.getCanonicalFile(),active=contained(activeDir,id),previous=contained(activeDir,".previous-"+id);String updatePrefix=contained(contained(root,"Updates"),"packages").getCanonicalPath()+File.separator;if(!source.isDirectory()||!source.getPath().startsWith(updatePrefix)||Files.isSymbolicLink(source.toPath()))return false;if(previous.exists())ModulePackage.deleteTree(previous);if(active.exists()&&!active.renameTo(previous))return false;if(!source.renameTo(active)){if(previous.exists())previous.renameTo(active);return false;}syncDir(activeDir);if(markPrivateCandidate(context,id))return true;rollbackPrivate(root,id);return false;}catch(IOException|RuntimeException e){return false;}
 }
 static File privateStage(Context context,String id){return privateStage(privateModules(context),id);}
 static File privateStage(File base,String id){
  try{
   File root=base.getCanonicalFile(),updates=contained(root,"Updates");
   if(!root.exists()&&!root.mkdirs())return null;
   if(!updates.exists()&&!updates.mkdirs())return null;
   return contained(updates,id+".part");
  }catch(IOException|RuntimeException e){return null;}
 }
 static boolean promotePrivate(Context context,String id){return promotePrivate(privateModules(context),id);}
 static boolean promotePrivate(File base,String id){
  if(!safe(id))return false;
  try{
   File root=base.getCanonicalFile(),updates=contained(root,"Updates"),activeDir=contained(root,"Modules");
   if(!activeDir.exists()&&!activeDir.mkdirs())return false;
   File staged=contained(updates,id+".part"),active=contained(activeDir,id),previous=contained(activeDir,".previous-"+id);
   if(!staged.isFile()||Files.isSymbolicLink(staged.toPath()))return false;
   if(previous.exists()&&!previous.delete())return false;
   if(active.exists()&&!active.renameTo(previous))return false;
   if(!staged.renameTo(active)){if(previous.exists())previous.renameTo(active);return false;}
   syncDir(activeDir);return true;
  }catch(IOException|RuntimeException e){return false;}
 }
 static final class ActiveModuleText{final String text;final boolean legacy;ActiveModuleText(String t,boolean l){text=t;legacy=l;}}
 static ActiveModuleText activeModuleText(Context context,String id,int maxBytes){return activeModuleText(privateModules(context),id,maxBytes);}
 static ActiveModuleText activeModuleText(File base,String id,int maxBytes){String text=activePrivateText(base,id,maxBytes);if(text==null)return null;try{File active=contained(contained(base.getCanonicalFile(),"Modules"),id);return new ActiveModuleText(text,active.isFile());}catch(IOException|RuntimeException e){return null;}}
 static String activePrivateText(Context context,String id,int maxBytes){
  ActiveModuleText x=activeModuleText(context,id,maxBytes);if(x==null)return null;
  if(!x.legacy)try{File active=activePrivateModule(context,id);if(active==null)return null;android.content.SharedPreferences p=context.getSharedPreferences("verified_assets",0);String expected=p.getString("manifest:"+id,null),actual=ModulePackage.digest(new File(active,ModulePackage.MANIFEST));if(expected==null){if(p.getString(id,null)==null||!p.edit().putString("manifest:"+id,actual).commit())return null;expected=actual;}if(!expected.equals(actual))return null;}catch(Exception e){return null;}
  return x.text;
 }
 static String activePrivateText(File base,String id,int maxBytes){
  if(!safe(id)||maxBytes<=0)return null;
  try{
   File root=base.getCanonicalFile(),activeDir=contained(root,"Modules"),active=contained(activeDir,id),file=active;
   if(active.isDirectory()&&!Files.isSymbolicLink(active.toPath())){file=new File(active,ModulePackage.MANIFEST).getCanonicalFile();String prefix=active.getCanonicalPath()+File.separator;if(!file.getPath().startsWith(prefix))return null;}
   if(!file.isFile()||Files.isSymbolicLink(file.toPath())||file.length()<=0||file.length()>maxBytes)return null;
   byte[] data=Files.readAllBytes(file.toPath());return new String(data,java.nio.charset.StandardCharsets.UTF_8);
  }catch(IOException|RuntimeException e){return null;}
 }
 static boolean remember(Context c,String id,String digest){
  android.content.SharedPreferences p=c.getSharedPreferences("verified_assets",0);
  String old=p.getString(id,null),oldManifest=p.getString("manifest:"+id,null);
  if(!remember(p,id,digest,old))return false;
  try{
   File active=activePrivateModule(c,id);if(active==null)return true;
   String manifestDigest=ModulePackage.digest(new File(active,ModulePackage.MANIFEST));
   android.content.SharedPreferences.Editor e=p.edit().putString("manifest:"+id,manifestDigest);
   if(oldManifest==null)e.remove("previous-manifest:"+id);else e.putString("previous-manifest:"+id,oldManifest);
   return e.commit();
  }catch(Exception e){return false;}
 }
 static boolean validReceipt(String id,String digest){
  return safe(id)&&digest!=null&&digest.matches("[0-9a-f]{64}");
 }
 static boolean remember(android.content.SharedPreferences p,String id,String digest,String old){
  if(p==null||!validReceipt(id,digest))return false;
  android.content.SharedPreferences.Editor e=p.edit().putString(id,digest);
  if(old==null)e.remove("previous:"+id);else e.putString("previous:"+id,old);
  return e.commit();
 }
 static byte[] verified(Context c,String id,int limit,boolean previous){
  if(!safe(id)||limit<=0)return null;
  String expected=c.getSharedPreferences("verified_assets",0).getString((previous?"previous:":"")+id,null);
  if(expected==null)return null;
  try{
   File dir=contained(privateModules(c),"Modules");
   File file=contained(dir,(previous?".previous-":"")+id);
   if(!file.isFile()||file.length()<1||file.length()>limit)return null;
   byte[] bytes=Files.readAllBytes(file.toPath());
   StringBuilder actual=new StringBuilder();
   for(byte b:java.security.MessageDigest.getInstance("SHA-256").digest(bytes))
    actual.append(String.format(java.util.Locale.ROOT,"%02x",b&255));
   return expected.contentEquals(actual)?bytes:null;
  }catch(Exception invalid){return null;}
 }
 static byte[] asset(Context c,String id,int limit){
  byte[] data=verified(c,id,limit,false);
  return data!=null?data:verified(c,id,limit,true);
 }
 static boolean markPrivateCandidate(Context c,String id){return safe(id)&&c.getSharedPreferences("module_health",0).edit().putBoolean("candidate:"+id,true).commit();}
 static boolean privateCandidatePending(Context c,String id){return safe(id)&&c.getSharedPreferences("module_health",0).getBoolean("candidate:"+id,false);}
 static int privateCandidateBootAttempts(Context c,String id){return safe(id)?c.getSharedPreferences("module_health",0).getInt("boot:"+id,0):0;}\n static int beginPrivateCandidateBoot(Context c,String id){
  if(!privateCandidatePending(c,id))return 0;android.content.SharedPreferences p=c.getSharedPreferences("module_health",0);int attempts=p.getInt("boot:"+id,0)+1;return p.edit().putInt("boot:"+id,attempts).commit()?attempts:-1;
 }
 static boolean clearPrivateCandidateBoot(Context c,String id){return c.getSharedPreferences("module_health",0).edit().remove("boot:"+id).commit();}
 static boolean clearPrivateCandidate(Context c,String id){return c.getSharedPreferences("module_health",0).edit().remove("boot:"+id).remove("candidate:"+id).commit();}
 static boolean recoverCrashLoopCandidate(Context c,String id,int threshold){
  if(threshold<1||!privateCandidatePending(c,id))return true;int attempts=c.getSharedPreferences("module_health",0).getInt("boot:"+id,0);if(attempts<threshold)return true;boolean ok=rollbackPrivate(c,id);if(ok)clearPrivateCandidate(c,id);return ok;
 }
 static boolean confirmPrivateHealthy(Context c,String id){
  if(!safe(id))return false;try{File dir=contained(privateModules(c),"Modules"),active=contained(dir,id),old=contained(dir,".previous-"+id);if(!active.exists())return false;
   android.content.SharedPreferences p=c.getSharedPreferences("verified_assets",0);if(!p.edit().remove("previous:"+id).remove("previous-manifest:"+id).commit())return false;
   if(!clearPrivateCandidate(c,id))return false;if(old.exists())ModulePackage.deleteTree(old);syncDir(dir);return true;}catch(IOException|RuntimeException e){return false;}
 }
 static boolean recoverPrivateCandidate(Context c,String id){if(!privateCandidatePending(c,id))return true;boolean ok=rollbackPrivate(c,id);if(ok)clearPrivateCandidate(c,id);return ok;}
 static boolean rollbackPrivate(Context context,String id){
  if(!safe(id))return false;boolean ok=rollbackPrivate(privateModules(context),id);if(!ok)return false;
  android.content.SharedPreferences p=context.getSharedPreferences("verified_assets",0);String previous=p.getString("previous:"+id,null);
  String previousManifest=p.getString("previous-manifest:"+id,null);
  android.content.SharedPreferences.Editor e=p.edit().remove("previous:"+id).remove("previous-manifest:"+id);
  if(previous==null)e.remove(id);else e.putString(id,previous);
  if(previousManifest==null)e.remove("manifest:"+id);else e.putString("manifest:"+id,previousManifest);
  return e.commit()&&clearPrivateCandidate(context,id);
 }
 static boolean rollbackPrivate(File base,String id){
  if(!safe(id))return false;
  try{
   File dir=contained(base,"Modules"),active=contained(dir,id),old=contained(dir,".previous-"+id),quarantined=contained(dir,".quarantined-"+id);
   if(old.exists()){if(active.exists())ModulePackage.deleteTree(active);if(!old.renameTo(active))return false;}
   else if(active.exists()){if(quarantined.exists())ModulePackage.deleteTree(quarantined);if(!active.renameTo(quarantined))return false;}
   syncDir(dir);return true;
  }catch(IOException|RuntimeException e){return false;}
 }
 static File stage(String id){
  try{return contained(contained(root(),"Updates"),id+".part");}
  catch(IOException e){return new File(root(),"invalid-stage");}
 }
 static boolean promote(String directory,String id){
  if(!safe(directory)||!safe(id)||!ensureLayout())return false;
  try{
   File r=root().getCanonicalFile(),staged=contained(contained(r,"Updates"),id+".part"),dir=contained(r,directory);
   File active=contained(dir,id),previous=contained(dir,".previous-"+id);
   if(!staged.isFile()||Files.isSymbolicLink(staged.toPath())||Files.isSymbolicLink(dir.toPath())||!dir.isDirectory())return false;
   if(previous.exists()&&!previous.delete())return false;
   if(active.exists()&&(Files.isSymbolicLink(active.toPath())||!active.renameTo(previous)))return false;
   if(!staged.renameTo(active)){if(previous.exists())previous.renameTo(active);return false;}
   syncDir(dir);return true;
  }catch(IOException|RuntimeException e){return false;}
 }
 static boolean rollback(String directory,String id){
  if(!safe(directory)||!safe(id)||!ensureLayout())return false;
  try{
   File r=root().getCanonicalFile(),dir=contained(r,directory),active=contained(dir,id),previous=contained(dir,".previous-"+id);
   if(!previous.isFile()||Files.isSymbolicLink(previous.toPath())||Files.isSymbolicLink(dir.toPath())||!dir.isDirectory())return false;
   File failed=contained(dir,".failed-"+id);
   if(failed.exists()&&!failed.delete())return false;
   if(active.exists()&&(Files.isSymbolicLink(active.toPath())||!active.renameTo(failed)))return false;
   if(!previous.renameTo(active)){if(failed.exists())failed.renameTo(active);return false;}
   if(failed.exists())failed.delete();syncDir(dir);return true;
  }catch(IOException|RuntimeException e){return false;}
 }
 private static boolean safe(String s){return s!=null&&!s.isEmpty()&&s.length()<=128&&!s.equals(".")&&!s.equals("..")&&s.indexOf('/')<0&&s.indexOf('\\')<0;}
 private static void syncDir(File d){try(FileInputStream in=new FileInputStream(d)){in.getFD().sync();}catch(Exception ignored){}}
 private LauncherdataStore(){}
}
