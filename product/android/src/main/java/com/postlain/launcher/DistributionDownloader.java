package com.postlain.launcher;
import java.io.*;
import java.net.*;
import java.security.MessageDigest;
final class DistributionDownloader {
 static final class Result { final File file;final long size;final byte[] sha256;Result(File f,long s,byte[] h){file=f;size=s;sha256=h;} }
 static Result download(String baseUrl,String objectKey,String artifactId,long expectedSize)throws IOException{
  if(baseUrl==null||!baseUrl.startsWith("https://")||!safeKey(objectKey)||!safeId(artifactId)||expectedSize<=0)throw new IOException("invalid download request");
  if(!LauncherdataStore.ensureLayout())throw new IOException("launcherdata unavailable");
  URL u=new URL(baseUrl+"/v1/artifacts/"+encodePath(objectKey));URLConnection raw=u.openConnection();if(!(raw instanceof HttpURLConnection))throw new IOException("https required");
  HttpURLConnection c=(HttpURLConnection)raw;c.setConnectTimeout(15000);c.setReadTimeout(30000);c.setInstanceFollowRedirects(false);c.setRequestProperty("Accept","application/octet-stream");
  int status=c.getResponseCode();if(status!=200)throw new IOException("http "+status);
  long declared=c.getContentLengthLong();if(declared>0&&declared!=expectedSize)throw new IOException("size mismatch");
  File dst=LauncherdataStore.stage(artifactId),tmp=new File(dst.getParentFile(),dst.getName()+".tmp");if(tmp.exists()&&!tmp.delete())throw new IOException("stale temp");
  long total=0;MessageDigest md;try{md=MessageDigest.getInstance("SHA-256");}catch(Exception e){throw new IOException(e);}
  try(InputStream in=new BufferedInputStream(c.getInputStream());FileOutputStream out=new FileOutputStream(tmp)){
   byte[] b=new byte[64*1024];int n;while((n=in.read(b))!=-1){total+=n;if(total>expectedSize)throw new IOException("artifact exceeds manifest size");out.write(b,0,n);md.update(b,0,n);}out.getFD().sync();
  }finally{c.disconnect();}
  if(total!=expectedSize){tmp.delete();throw new IOException("artifact truncated");}
  if(dst.exists()&&!dst.delete()){tmp.delete();throw new IOException("staging busy");}
  if(!tmp.renameTo(dst)){tmp.delete();throw new IOException("staging commit failed");}
  return new Result(dst,total,md.digest());
 }
 private static boolean safeId(String s){return s!=null&&!s.isEmpty()&&s.length()<=128&&s.indexOf('/')<0&&s.indexOf('\\')<0&&!s.equals(".")&&!s.equals("..");}
 private static boolean safeKey(String s){return s!=null&&!s.isEmpty()&&s.length()<=512&&!s.startsWith("/")&&!s.contains("..")&&s.indexOf('\\')<0;}
 private static String encodePath(String s)throws IOException{StringBuilder o=new StringBuilder();for(String part:s.split("/")){if(part.isEmpty())throw new IOException("bad key");if(o.length()>0)o.append('/');o.append(URLEncoder.encode(part,"UTF-8").replace("+","%20"));}return o.toString();}
 private DistributionDownloader(){}
}
