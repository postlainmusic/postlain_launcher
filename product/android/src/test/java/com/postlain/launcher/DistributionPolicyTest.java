package com.postlain.launcher;
import org.junit.Test;
import static org.junit.Assert.*;
public final class DistributionPolicyTest {
 @Test public void ownerThemeRequiresProvisionedMatchingBrand(){assertTrue(DistributionPolicy.allows(0,"postlain",0,42,0,42));assertFalse(DistributionPolicy.allows(0,"community",0,42,0,42));assertFalse(DistributionPolicy.allows(0,"postlain",0,0,0,0));assertFalse(DistributionPolicy.allows(0,"postlain",0,41,0,42));}
 @Test public void capabilitiesAreFailClosed(){assertTrue(DistributionPolicy.allows(1,"postlain",3,0,3,0));assertFalse(DistributionPolicy.allows(1,"postlain",4,0,3,0));}
 @Test public void startupCatalogCompatibilityProtectsFoundation141(){assertTrue(DistributionPolicy.startupHostCompatible(0,141));assertFalse(DistributionPolicy.startupHostCompatible(DistributionPolicy.STARTUP_REQUIRES_FOUNDATION_142,141));assertTrue(DistributionPolicy.startupHostCompatible(DistributionPolicy.STARTUP_REQUIRES_FOUNDATION_142,142));assertFalse(DistributionPolicy.startupHostCompatible(DistributionPolicy.STARTUP_REQUIRES_FOUNDATION_142|1,142));}
 @Test public void apkWithNoCapabilityIsAllowedWithoutThemeBrand(){assertTrue(DistributionPolicy.allows(2,"postlain",0,0,0,0));}
}
