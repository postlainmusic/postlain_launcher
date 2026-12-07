package com.postlain.launcher;
import org.junit.Test;
import static org.junit.Assert.*;
public final class SignerContinuityPolicyTest {
 private static byte[] d(int x){return new byte[]{(byte)x,(byte)(x>>>8),7};}
 @Test public void unchangedSingleSignerAccepted(){assertTrue(SignerContinuityPolicy.compatible(new byte[][]{d(1)},false,new byte[][]{d(1)},false));}
 @Test public void rotatedSingleSignerLineageAccepted(){assertTrue(SignerContinuityPolicy.compatible(new byte[][]{d(1)},false,new byte[][]{d(2),d(1)},false));}
 @Test public void unrelatedSignerRejected(){assertFalse(SignerContinuityPolicy.compatible(new byte[][]{d(1)},false,new byte[][]{d(2)},false));}
 @Test public void multiSignerRequiresExactSet(){assertTrue(SignerContinuityPolicy.compatible(new byte[][]{d(1),d(2)},true,new byte[][]{d(2),d(1)},true));assertFalse(SignerContinuityPolicy.compatible(new byte[][]{d(1),d(2)},true,new byte[][]{d(1)},true));}
 @Test public void singleToMultiDoesNotUseLooseOverlap(){assertFalse(SignerContinuityPolicy.compatible(new byte[][]{d(1)},false,new byte[][]{d(1),d(2)},true));}
}
