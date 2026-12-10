package com.postlain.launcher;

import static org.junit.Assert.*;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.junit.Test;

public class PrivateModuleStoreTest {
 @org.junit.Rule public org.junit.rules.TemporaryFolder tmp=new org.junit.rules.TemporaryFolder();
 @Test public void startupModulePromotesAndReadsWithoutSharedStorage() throws Exception {
  File c=tmp.newFolder();
  File staged=LauncherdataStore.privateStage(c,"postlain.startup");
  assertNotNull(staged);
  Files.write(staged.toPath(),"{\"schema\":\"postlain.startup.v1\"}".getBytes(StandardCharsets.UTF_8));
  assertTrue(LauncherdataStore.promotePrivate(c,"postlain.startup"));
  assertEquals("{\"schema\":\"postlain.startup.v1\"}",LauncherdataStore.activePrivateText(c,"postlain.startup",65536));
 }
 @Test public void privateStoreRejectsTraversalAndOversize() throws Exception {
  File c=tmp.newFolder();
  assertNull(LauncherdataStore.privateStage(c,"../boot"));
  File staged=LauncherdataStore.privateStage(c,"postlain.big");
  assertNotNull(staged);
  Files.write(staged.toPath(),new byte[32]);
  assertTrue(LauncherdataStore.promotePrivate(c,"postlain.big"));
  assertNull(LauncherdataStore.activePrivateText(c,"postlain.big",16));
 }
}
