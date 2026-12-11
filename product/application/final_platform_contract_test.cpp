#include "product/application/host_capabilities.hpp"
#include "product/application/action_registry.hpp"
#include "product/application/localization_runtime.hpp"
#include "product/application/security_policy.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x);return 1;}}while(false)
using namespace postlain::product;
int main(){LocalizationRuntime l;CHECK(l.add({"vi","warning","Cảnh báo"})==PLF_OK);CHECK(l.set_locale("vi")==PLF_OK);CHECK(l.lookup("warning")=="Cảnh báo");CHECK(ModuleSecurityPolicy::validate_id("home.search-v2")==PLF_OK);CHECK(ModuleSecurityPolicy::validate_uri("home","module://home/a.png")==PLF_OK);CHECK(ModuleSecurityPolicy::validate_uri("home","module://other/a.png")!=PLF_OK);ActionRegistry a(HostCapabilityManifest::kCapabilities);[[maybe_unused]] uint64_t h=0;CHECK(a.request(HostAction::FilePicker,kCapFilePicker,10,h)==PLF_OK);CHECK(a.request(HostAction::PackageLaunch,kCapPackageLaunch,10,h)==PLF_OK);CHECK(a.request(HostAction::SecureStore,kCapSecureStorage,10,h)==PLF_OK);return 0;}
