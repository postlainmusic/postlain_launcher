package com.postlain.launcher;

import static org.junit.Assert.*;
import org.junit.Test;

public final class PermissionBootstrapPolicyTest {
 @Test public void denialRequiresExplicitRetry(){
  PermissionBootstrapPolicy p=new PermissionBootstrapPolicy();
  p.markRuntimePrompted();
  assertTrue(p.needsUserRetry(false,false));
  assertFalse(p.needsUserRetry(true,true));
 }
 @Test public void specialPromptIsOneShotUntilRetryReset(){
  PermissionBootstrapPolicy p=new PermissionBootstrapPolicy();
  p.markSpecialAttempted(2);
  assertTrue(p.specialAttempted(2));
  assertTrue(p.needsUserRetry(true,false));
  p.reset();
  assertFalse(p.specialAttempted(2));
  assertFalse(p.runtimePrompted());
  assertFalse(p.needsUserRetry(true,false));
 }
 @Test(expected=IllegalArgumentException.class) public void invalidSpecialIndexFailsClosed(){
  new PermissionBootstrapPolicy().markSpecialAttempted(31);
 }
}
