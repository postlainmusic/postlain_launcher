package com.postlain.launcher;

import static org.junit.Assert.*;
import android.content.Context;
import androidx.test.core.app.ApplicationProvider;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.junit.Test;

public class PrivateModuleStoreTest {
 @Test public void bootModulePromotesAndReadsWithoutSharedStorage() throws Exception {
  Context c=ApplicationProvider.getApplicationContext();
  File staged=LauncherdataStore.privateStage(c,"postlain.boot");
  assertNotNull(staged);
  Files.write(staged.toPath(),"{\"schema\":\"postlain.boot.v1\"}".getBytes(StandardCharsets.UTF_8));
  assertTrue(LauncherdataStore.promotePrivate(c,"postlain.boot"));
  assertEquals("{\"schema\":\"postlain.boot.v1\"}",LauncherdataStore.activePrivateText(c,"postlain.boot",65536));
 }
 @Test public void privateStoreRejectsTraversalAndOversize() throws Exception {
  Context c=ApplicationProvider.getApplicationContext();
  assertNull(LauncherdataStore.privateStage(c,"../boot"));
  File staged=LauncherdataStore.privateStage(c,"postlain.big");
  assertNotNull(staged);
  Files.write(staged.toPath(),new byte[32]);
  assertTrue(LauncherdataStore.promotePrivate(c,"postlain.big"));
  assertNull(LauncherdataStore.activePrivateText(c,"postlain.big",16));
 }
}
