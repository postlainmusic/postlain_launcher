#pragma once
#include <cstdint>
namespace postlain::product {
enum HostCapability : uint64_t{
 kCapIdentityGoogle=1ull<<0,kCapOpenHttps=1ull<<1,kCapPermissionCenter=1ull<<2,kCapAndroidSettings=1ull<<3,
 kCapVerifiedApkInstall=1ull<<4,kCapNavigation=1ull<<5,kCapSystemAppIcon=1ull<<6,kCapImageTexture=1ull<<7,
 kCapMotion=1ull<<8,kCapThemeTokens=1ull<<9,kCapSemanticInput=1ull<<10,kCapAccessibility=1ull<<11
};
struct HostCapabilityManifest{
 static constexpr uint32_t kMajor=1,kMinor=0;
 static constexpr uint64_t kCapabilities=kCapIdentityGoogle|kCapOpenHttps|kCapPermissionCenter|kCapAndroidSettings|
  kCapVerifiedApkInstall|kCapNavigation|kCapSystemAppIcon|kCapImageTexture|kCapMotion|kCapThemeTokens|kCapSemanticInput|kCapAccessibility;
 [[nodiscard]] static constexpr bool supports(uint64_t required)noexcept{return (required&~kCapabilities)==0;}
};
}
