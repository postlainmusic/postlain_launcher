package com.postlain.launcher;

import static org.junit.Assert.*;
import java.io.File;
import java.nio.file.Files;
import java.security.MessageDigest;
import org.junit.Test;

public class ModuleRecoveryStoreTest {
 @org.junit.Rule public org.junit.rules.TemporaryFolder tmp=new org.junit.rules.TemporaryFolder();
 private static String sha(byte[] b)throws Exception{
  StringBuilder s=new StringBuilder();
  for(byte x:MessageDigest.getInstance("SHA-256").digest(b))s.append(String.format(java.util.Locale.ROOT,"%02x",x&255));
  return s.toString();
 }
 @Test public void promotionKeepsPreviousAndRollbackRestoresIt()throws Exception{
  File root=tmp.newFolder();
  byte[] v1="module-v1".getBytes(java.nio.charset.StandardCharsets.UTF_8);
  byte[] v2="module-v2".getBytes(java.nio.charset.StandardCharsets.UTF_8);
  File s1=LauncherdataStore.privateStage(root,"postlain.startup"); Files.write(s1.toPath(),v1);
  assertTrue(LauncherdataStore.promotePrivate(root,"postlain.startup"));
  File s2=LauncherdataStore.privateStage(root,"postlain.startup"); Files.write(s2.toPath(),v2);
  assertTrue(LauncherdataStore.promotePrivate(root,"postlain.startup"));
  assertArrayEquals(v2,Files.readAllBytes(new File(root,"Modules/postlain.startup").toPath()));
  assertArrayEquals(v1,Files.readAllBytes(new File(root,"Modules/.previous-postlain.startup").toPath()));
  assertTrue(LauncherdataStore.rollbackPrivate(root,"postlain.startup"));
  assertArrayEquals(v1,Files.readAllBytes(new File(root,"Modules/postlain.startup").toPath()));
 }
 @Test public void digestReceiptRejectsMalformedDigest(){
  android.content.SharedPreferences p=org.mockito.Mockito.mock(android.content.SharedPreferences.class);
  assertFalse(LauncherdataStore.remember(p,"postlain.startup","bad",null));
 }
}