package com.postlain.framework.ecosystem;
import static org.junit.Assert.*;
import org.junit.Test;
public final class PostlainTrustedClockPolicyTest {
 @Test public void sameBootAdvancesFloor(){assertEquals(1300,PostlainTrustedClockPolicy.validate(1300,400,1000,100,900,5));}
 @Test(expected=SecurityException.class) public void sameBootRollbackRejected(){PostlainTrustedClockPolicy.validate(1100,400,1000,100,900,5);}
 @Test(expected=SecurityException.class) public void rebootCannotGoBehindTrustedWall(){PostlainTrustedClockPolicy.validate(900,20,1000,100,900,5);}
 @Test(expected=SecurityException.class) public void wallRollbackCannotMasqueradeAsNewBoot(){PostlainTrustedClockPolicy.validate(1100,400,1000,100,900,5);}
 @Test public void toleranceAllowsSmallClockSkew(){assertEquals(996,PostlainTrustedClockPolicy.validate(996,20,1000,100,900,5));}
}
