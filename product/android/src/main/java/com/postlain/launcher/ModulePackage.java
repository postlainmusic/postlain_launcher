package com.postlain.launcher;
import org.json.JSONObject;
import java.io.*;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.*;
import java.util.zip.*;

/** Fail-closed .plm package extraction. The archive digest is verified by DistributionDownloader first. */
final class ModulePackage {
 static final String MANIFEST="manifest.json";
 static File unpack(File archive,File stagingRoot,String moduleId,long maxExpanded)throws Exception{
  if(archive==null||!archive.isFile()||Files.isSymbolicLink(archive.toPath())||stagingRoot==null||!safeId(moduleId)||maxExpanded<=0)throw new SecurityException("module package input");
  File root=new File(stagingRoot,moduleId+".unpack").getCanonicalFile();deleteTree(root);if(!root.mkdirs())throw new IOException("package staging");
  Set<String> names=new HashSet<>();long total=0;int count=0;
  try(ZipInputStream zin=new ZipInputStream(new BufferedInputStream(new FileInputStream(archive)))){
   for(ZipEntry e;(e=zin.getNextEntry())!=null;){String name=e.getName();if(e.isDirectory()){zin.closeEntry();continue;}if(++count>128||!safePath(name)||!names.add(name))throw new SecurityException("package entry");
    File out=new File(root,name).getCanonicalFile();String prefix=root.getPath()+File.separator;if(!out.getPath().startsWith(prefix))throw new SecurityException("package containment");
    File parent=out.getParentFile();if(!parent.exists()&&!parent.mkdirs())throw new IOException("package directory");if(Files.isSymbolicLink(parent.toPath()))throw new SecurityException("package symlink");
    try(FileOutputStream fos=new FileOutputStream(out)){byte[] b=new byte[32768];int n;while((n=zin.read(b))!=-1){total=Math.addExact(total,n);if(total>maxExpanded)throw new SecurityException("package expanded budget");fos.write(b,0,n);}fos.getFD().sync();}zin.closeEntry();
   }
  }catch(Exception ex){deleteTree(root);throw ex;}
  File manifest=new File(root,MANIFEST);if(!manifest.isFile())throw new SecurityException("package manifest");
  JSONObject j=new JSONObject(new String(Files.readAllBytes(manifest.toPath()),java.nio.charset.StandardCharsets.UTF_8));
  if(!moduleId.equals(j.getString("id")))throw new SecurityException("package identity");
  if(j.optInt("package_format",1)!=1)throw new SecurityException("package format");
  if(j.getLong("version")<=0||j.getInt("contract_version")!=1)throw new SecurityException("package contract");
  verifyDependencies(j);verifyBudget(j);verifyDeclaredFiles(root,j,names);return root;
 }
 static JSONObject manifest(File root,int maxBytes)throws Exception{File f=new File(root,MANIFEST).getCanonicalFile();if(!f.isFile()||f.length()<1||f.length()>maxBytes)throw new SecurityException("manifest bounds");return new JSONObject(new String(Files.readAllBytes(f.toPath()),java.nio.charset.StandardCharsets.UTF_8));}
 private static void verifyDependencies(JSONObject j)throws Exception{
  org.json.JSONArray a=j.optJSONArray("dependencies");if(a==null)return;if(a.length()>64)throw new SecurityException("dependency count");
  Set<String> ids=new HashSet<>();for(int i=0;i<a.length();i++){JSONObject d=a.getJSONObject(i);String id=d.getString("id");long version=d.getLong("minimum_version");if(!safeId(id)||version<=0||!ids.add(id))throw new SecurityException("dependency declaration");if(d.has("optional")&&!(d.get("optional") instanceof Boolean))throw new SecurityException("dependency optional");}
 }
 private static void verifyBudget(JSONObject j)throws Exception{
  JSONObject b=j.optJSONObject("budget");if(b==null)return;String[] keys={"ram_bytes","vram_bytes","storage_bytes","cpu_permille","gpu_permille","background_permille"};for(String k:keys)if(b.has(k)){long v=b.getLong(k);if(v<0||(k.endsWith("permille")&&v>1000))throw new SecurityException("module budget");}
 }
 private static void verifyDeclaredFiles(File root,JSONObject j,Set<String> names)throws Exception{
  Set<String> declared=new HashSet<>();declared.add(MANIFEST);org.json.JSONArray a=j.optJSONArray("assets");if(a!=null)for(int i=0;i<a.length();i++){JSONObject x=a.getJSONObject(i);String p=x.getString("path"),sha=x.getString("sha256").toLowerCase(Locale.ROOT);long size=x.getLong("byte_size");if(!safePath(p)||!sha.matches("[0-9a-f]{64}")||size<=0||!declared.add(p))throw new SecurityException("asset declaration");File f=new File(root,p).getCanonicalFile();if(!f.isFile()||f.length()!=size||!digest(f).equals(sha))throw new SecurityException("asset integrity");}
  if(!declared.equals(names))throw new SecurityException("undeclared package file");
 }
 static String digest(File f)throws Exception{MessageDigest md=MessageDigest.getInstance("SHA-256");try(InputStream in=new BufferedInputStream(new FileInputStream(f))){byte[] b=new byte[32768];for(int n;(n=in.read(b))!=-1;)md.update(b,0,n);}StringBuilder s=new StringBuilder(64);for(byte b:md.digest())s.append(String.format(Locale.ROOT,"%02x",b&255));return s.toString();}
 static void deleteTree(File f)throws IOException{if(f==null||!f.exists())return;if(Files.isSymbolicLink(f.toPath())){Files.delete(f.toPath());return;}if(f.isDirectory()){File[] c=f.listFiles();if(c==null)throw new IOException("directory unreadable");for(File x:c)deleteTree(x);}Files.deleteIfExists(f.toPath());}
 private static boolean safeId(String s){return s!=null&&s.matches("[A-Za-z0-9_.-]{1,128}");}
 private static boolean safePath(String s){return s!=null&&!s.isEmpty()&&s.length()<=256&&!s.startsWith("/")&&!s.endsWith("/")&&!s.contains("..")&&s.indexOf('\\')<0&&s.indexOf(':')<0;}
 private ModulePackage(){}
}
