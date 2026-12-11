#include "product/application/host_capabilities.hpp"
#include "product/application/module_manifest_v2.hpp"
#include "product/application/module_composition.hpp"
#include "product/application/platform_services.hpp"
#include "product/application/theme_runtime.hpp"
#include "product/application/motion_runtime.hpp"
#include "product/application/media_runtime.hpp"
#include <cassert>
using namespace postlain::product;
int main(){
 static_assert(HostCapabilityManifest::kMajor==2);
 ModuleManifestV2 home{"unknown.home","",1,1,kCapHierarchicalModules|kCapExtensionSlots|kCapPresentationLayout,0,2,0,1,1,true,{128<<20,32<<20,256<<20,300,300,100},{{"unknown.home","home.search","ui.search",1,0,ExtensionCardinality::Single}},{},{}};
 ModuleManifestV2 search{"unknown.search","unknown.home",1,1,kCapHierarchicalModules|kCapExtensionSlots|kCapVersionedServices,0,2,0,1,1,true,{64<<20,16<<20,64<<20,150,150,50},{{"unknown.search","search.providers","search.provider",1,0,ExtensionCardinality::Multiple}},{{"unknown.search","home.search","search.box",1,0,0}},{}};
 ModuleManifestV2 provider{"unknown.games","unknown.search",1,1,kCapHierarchicalModules|kCapExtensionSlots,0,2,0,1,1,true,{16<<20,4<<20,16<<20,50,50,20},{},{{"unknown.games","search.providers","games",1,0,0}},{{"postlain.search",1,0,false}}};
 assert(validate_manifest_v2(home)&&validate_manifest_v2(search)&&validate_manifest_v2(provider));
 ModuleComposition c;for([[maybe_unused]] auto&p:home.extension_points)assert(c.expose(p)==PLF_OK);for([[maybe_unused]] auto&p:search.extension_points)assert(c.expose(p)==PLF_OK);for([[maybe_unused]] auto&m:search.mounts)assert(c.mount(m)==PLF_OK);for([[maybe_unused]] auto&m:provider.mounts)assert(c.mount(m)==PLF_OK);
 [[maybe_unused]] int svc=42;assert(c.publish({"unknown.search","postlain.search",1,0,&svc})==PLF_OK);ServiceLoan l{};assert(c.acquire("unknown.games","postlain.search",1,0,l)==PLF_OK&&l.instance==&svc);
 BudgetTree budgets;assert(budgets.assign("unknown.home","",{128<<20,32<<20,256<<20,300,300,100,16000})==PLF_OK);assert(budgets.assign("unknown.search","unknown.home",{64<<20,16<<20,64<<20,150,150,50,16000})==PLF_OK);
 MotionRuntime motion;assert(motion.define({"module.fade",MotionProperty::Opacity,MotionCurve::EaseInOut,false,{{0,0},{300,1}}})==PLF_OK);
 ThemeRuntime theme;assert(theme.activate("unknown.theme",7,{{"surface.background",ThemeValueKind::Color,0x050509ff,0,{}}})==PLF_OK);
 MediaRuntime media;[[maybe_unused]] uint64_t mid=0;assert(media.open({"unknown.media","module://unknown.media/demo.mp4",MediaKind::Video,false,false},1000,mid)==PLF_OK);
 ScopedStorage storage("/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata");std::string path;assert(storage.resolve({"unknown.search","index.bin",ResourceScheme::Module,4096},path)==PLF_OK);
 NetworkBroker net;[[maybe_unused]] NetworkTicket ticket{};assert(net.admit({"unknown.search","https://example.invalid/index","GET",1000,4096},ticket)==PLF_OK);
 assert(c.release(l.handle)==PLF_OK);return 0;
}
