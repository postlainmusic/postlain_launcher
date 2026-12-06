package com.postlain.launcher;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
final class DistributionCatalogClient {
 static byte[] fetch(String baseUrl,int maxBytes)throws IOException{
  if(baseUrl==null||!baseUrl.startsWith("https://")||maxBytes<=0||maxBytes>1024*1024)throw new IOException("invalid catalog request");
  HttpURLConnection c=(HttpURLConnection)new URL(baseUrl+"/v1/catalog").openConnection();c.setConnectTimeout(10000);c.setReadTimeout(15000);c.setInstanceFollowRedirects(false);c.setRequestProperty("Accept","application/json");
  if(c.getResponseCode()!=200)throw new IOException("catalog http "+c.getResponseCode());
  try(InputStream in=new BufferedInputStream(c.getInputStream());ByteArrayOutputStream out=new ByteArrayOutputStream()){
   byte[] b=new byte[8192];int n,total=0;while((n=in.read(b))!=-1){total+=n;if(total>maxBytes)throw new IOException("catalog too large");out.write(b,0,n);}return out.toByteArray();
  }finally{c.disconnect();}
 }
 private DistributionCatalogClient(){}
}
