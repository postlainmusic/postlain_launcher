#include "product/application/host_capabilities.hpp"
#include "product/application/action_registry.hpp"
#include "product/application/localization_runtime.hpp"
#include "product/application/security_policy.hpp"
#include <cassert>
using namespace postlain::product;
int main(){LocalizationRuntime l;assert(l.add({"vi","warning","Cảnh báo"})==PLF_OK);assert(l.set_locale("vi")==PLF_OK);assert(l.lookup("warning")=="Cảnh báo");assert(ModuleSecurityPolicy::validate_id("home.search-v2")==PLF_OK);assert(ModuleSecurityPolicy::validate_uri("home","module://home/a.png")==PLF_OK);assert(ModuleSecurityPolicy::validate_uri("home","module://other/a.png")!=PLF_OK);ActionRegistry a(HostCapabilityManifest::kCapabilities);[[maybe_unused]] uint64_t h=0;assert(a.request(HostAction::FilePicker,kCapFilePicker,10,h)==PLF_OK);assert(a.request(HostAction::PackageLaunch,kCapPackageLaunch,10,h)==PLF_OK);assert(a.request(HostAction::SecureStore,kCapSecureStorage,10,h)==PLF_OK);return 0;}
