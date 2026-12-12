#include "product/application/host_capabilities.hpp"
#include "product/application/action_registry.hpp"
int main(){using namespace postlain::product;
 static_assert(HostCapabilityManifest::kMajor==2);
 static_assert(HostCapabilityManifest::kFoundationRelease==142);
 static_assert(HostCapabilityManifest::supports(kCapIdentityGoogle|kCapSystemAppIcon));
 static_assert(HostCapabilityManifest::supports(kCapHierarchicalModules|kCapExtensionSlots|kCapVersionedServices|kCapPresentationLayout|kCapMediaPlayback|kCapHotComposition));
 static_assert(!HostCapabilityManifest::supports(1ull<<63));
 ActionRegistry a(HostCapabilityManifest::kCapabilities);uint64_t h=0;
 return a.request(HostAction::IdentityGoogleSignIn,kCapIdentityGoogle,1,h)==PLF_OK?0:1;
}