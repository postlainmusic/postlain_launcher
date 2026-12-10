package com.postlain.launcher;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.File;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.Locale;

/** Reads only verified assets contained by an activated private module directory. */
final class ModuleAssetLoader {
 static final class Image { final String uri,sha256;final long revision;final int width,height;final int[] argb;Image(String u,String s,long r,int w,int h,int[] p){uri=u;sha256=s;revision=r;width=w;height=h;argb=p;} }
 static Image[] load(File moduleDir,String moduleId,JSONObject manifest,long storageBudget,long ramBudget)throws Exception{
  if(moduleDir==null||!moduleDir.isDirectory()||Files.isSymbolicLink(moduleDir.toPath())||!safeId(moduleId))throw new SecurityException("module asset root");
  JSONArray assets=manifest.optJSONArray("assets");if(assets==null)return new Image[0];if(assets.length()>64)throw new SecurityException("asset count");
  Image[] out=new Image[assets.length()];long storage=0,ram=0;
  File root=moduleDir.getCanonicalFile();
  for(int i=0;i<assets.length();i++){
   JSONObject a=assets.getJSONObject(i);if(a.length()!=5)throw new SecurityException("asset schema");
   String path=a.getString("path"),type=a.getString("type"),sha=a.getString("sha256").toLowerCase(Locale.ROOT);long revision=a.getLong("revision"),size=a.getLong("byte_size");
   if(!safePath(path)||!"image".equals(type)||!sha.matches("[0-9a-f]{64}")||revision<=0||size<=0)throw new SecurityException("asset manifest");
   File file=new File(root,path).getCanonicalFile();String prefix=root.getPath()+File.separator;
   if(!file.getPath().startsWith(prefix)||!file.isFile()||Files.isSymbolicLink(file.toPath())||file.length()!=size)throw new SecurityException("asset containment");
   storage=Math.addExact(storage,size);if(storageBudget>0&&storage>storageBudget)throw new SecurityException("asset storage budget");
   byte[] bytes=Files.readAllBytes(file.toPath());if(!MessageDigest.isEqual(MessageDigest.getInstance("SHA-256").digest(bytes),hex(sha)))throw new SecurityException("asset digest");
   Bitmap b=BitmapFactory.decodeByteArray(bytes,0,bytes.length);if(b==null||b.getWidth()>4096||b.getHeight()>4096)throw new SecurityException("asset decode");
   long decoded=Math.multiplyExact(Math.multiplyExact((long)b.getWidth(),(long)b.getHeight()),4L);ram=Math.addExact(ram,decoded);if(ramBudget>0&&ram>ramBudget){b.recycle();throw new SecurityException("asset ram budget");}
   int[] px=new int[b.getWidth()*b.getHeight()];b.getPixels(px,0,b.getWidth(),0,0,b.getWidth(),b.getHeight());out[i]=new Image("module://"+moduleId+"/"+path,sha,revision,b.getWidth(),b.getHeight(),px);b.recycle();
  }return out;
 }
 private static boolean safeId(String s){return s!=null&&s.matches("[A-Za-z0-9_.-]{1,128}");}
 private static boolean safePath(String s){return s!=null&&!s.isEmpty()&&s.length()<=256&&!s.startsWith("/")&&!s.contains("..")&&s.indexOf('\\')<0;}
 private static byte[] hex(String s){byte[] o=new byte[32];for(int i=0;i<32;i++)o[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);return o;}
 private ModuleAssetLoader(){}
}
