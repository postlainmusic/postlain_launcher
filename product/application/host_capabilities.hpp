#pragma once
#include <cstdint>
namespace postlain::product {
// Application Platform capability ABI. Append-only bit assignments: published
// module manifests persist outside the APK and must remain negotiable.
enum HostCapability : uint64_t{
 kCapIdentityGoogle=1ull<<0,kCapOpenHttps=1ull<<1,kCapPermissionCenter=1ull<<2,kCapAndroidSettings=1ull<<3,
 kCapVerifiedApkInstall=1ull<<4,kCapNavigation=1ull<<5,kCapSystemAppIcon=1ull<<6,kCapImageTexture=1ull<<7,
 kCapMotion=1ull<<8,kCapThemeTokens=1ull<<9,kCapSemanticInput=1ull<<10,kCapAccessibility=1ull<<11,
 kCapHierarchicalModules=1ull<<12,kCapExtensionSlots=1ull<<13,kCapVersionedServices=1ull<<14,kCapTypedEvents=1ull<<15,
 kCapPresentationLayout=1ull<<16,kCapRichTypography=1ull<<17,kCapVisualMaterials=1ull<<18,kCapMotionTimeline=1ull<<19,
 kCapModuleResources=1ull<<20,kCapThemeRuntime=1ull<<21,kCapAudioHaptics=1ull<<22,kCapMediaPlayback=1ull<<23,
 kCapScopedStorage=1ull<<24,kCapSecureStorage=1ull<<25,kCapNetworkRuntime=1ull<<26,kCapIdentitySession=1ull<<27,
 kCapSystemEvents=1ull<<28,kCapRuntimeBudgets=1ull<<29,kCapStateMigration=1ull<<30,kCapHotComposition=1ull<<31,
 kCapLocalization=1ull<<32,kCapDiagnostics=1ull<<33,kCapFilePicker=1ull<<34,kCapPackageLaunch=1ull<<35,
 kCapNotifications=1ull<<36,kCapAudioFocus=1ull<<37,kCapControllerHaptics=1ull<<38,kCapModuleMessaging=1ull<<39
};
struct HostCapabilityManifest{
 static constexpr uint32_t kMajor=2,kMinor=0;
 static constexpr uint32_t kFoundationRelease=142;
 static constexpr uint64_t kCapabilities=
  kCapIdentityGoogle|kCapOpenHttps|kCapPermissionCenter|kCapAndroidSettings|kCapVerifiedApkInstall|kCapNavigation|
  kCapSystemAppIcon|kCapImageTexture|kCapMotion|kCapThemeTokens|kCapSemanticInput|kCapAccessibility|
  kCapHierarchicalModules|kCapExtensionSlots|kCapVersionedServices|kCapTypedEvents|kCapPresentationLayout|
  kCapRichTypography|kCapVisualMaterials|kCapMotionTimeline|kCapModuleResources|kCapThemeRuntime|kCapAudioHaptics|
  kCapMediaPlayback|kCapScopedStorage|kCapSecureStorage|kCapNetworkRuntime|kCapIdentitySession|kCapSystemEvents|
  kCapRuntimeBudgets|kCapStateMigration|kCapHotComposition|kCapLocalization|kCapDiagnostics|kCapFilePicker|
  kCapPackageLaunch|kCapNotifications|kCapAudioFocus|kCapControllerHaptics|kCapModuleMessaging;
 [[nodiscard]] static constexpr bool supports(uint64_t required)noexcept{return (required&~kCapabilities)==0;}
};
}
