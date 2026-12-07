package com.postlain.launcher;
import java.io.*;
import java.net.*;
import java.util.Locale;
final class DistributionCatalogClient {
 private static URL endpoint(String base,String path)throws IOException{
  if(base==null||!base.equals(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN)||base.endsWith("/"))throw new IOException("untrusted distribution origin");
  URL root=new URL(base),u=new URL(root,path);
  if(!"https".equalsIgnoreCase(root.getProtocol())||root.getUserInfo()!=null||root.getPort()!=-1||
     !root.getProtocol().equalsIgnoreCase(u.getProtocol())||!root.getHost().equalsIgnoreCase(u.getHost())||
     u.getUserInfo()!=null||u.getPort()!=-1)throw new IOException("untrusted distribution endpoint");
  return u;
 }
 static byte[] fetch(String baseUrl,int maxBytes)throws IOException{
  if(maxBytes<=0||maxBytes>1024*1024)throw new IOException("invalid catalog request");
  HttpURLConnection c=(HttpURLConnection)endpoint(baseUrl,"/v1/catalog").openConnection();
  c.setConnectTimeout(10000);c.setReadTimeout(15000);c.setInstanceFollowRedirects(false);c.setUseCaches(false);
  c.setRequestProperty("Accept","application/json");
  if(c.getResponseCode()!=200)throw new IOException("catalog http "+c.getResponseCode());
  String type=c.getContentType();
  if(type==null||!type.toLowerCase(Locale.ROOT).startsWith("application/json"))throw new IOException("catalog content type");
  try(InputStream in=new BufferedInputStream(c.getInputStream());ByteArrayOutputStream out=new ByteArrayOutputStream()){
   byte[] b=new byte[8192];int n,total=0;while((n=in.read(b))!=-1){total+=n;if(total>maxBytes)throw new IOException("catalog too large");out.write(b,0,n);}return out.toByteArray();
  }finally{c.disconnect();}
 }
 private DistributionCatalogClient(){}
}
