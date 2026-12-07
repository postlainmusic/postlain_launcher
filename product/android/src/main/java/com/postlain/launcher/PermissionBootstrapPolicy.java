package com.postlain.launcher;

/** Pure state machine for one-shot permission bootstrap attempts. */
final class PermissionBootstrapPolicy {
 private int specialAttemptedMask;
 private boolean runtimePrompted;
 void markRuntimePrompted(){runtimePrompted=true;}
 boolean runtimePrompted(){return runtimePrompted;}
 boolean specialAttempted(int index){return index>=0&&index<31&&(specialAttemptedMask&(1<<index))!=0;}
 void markSpecialAttempted(int index){if(index<0||index>=31)throw new IllegalArgumentException();specialAttemptedMask|=1<<index;}
 boolean needsUserRetry(boolean runtimeComplete,boolean allComplete){return (runtimePrompted&&!runtimeComplete)||(specialAttemptedMask!=0&&!allComplete);}
 void reset(){runtimePrompted=false;specialAttemptedMask=0;}
}
