#include "product/application/host_capabilities.hpp"
#include "product/application/module_composition.hpp"
#include "product/application/platform_services.hpp"
#include "product/application/theme_runtime.hpp"
#include "product/application/motion_runtime.hpp"
#include "product/application/media_runtime.hpp"
#include "product/application/module_bus.hpp"
#include "product/application/hot_composition.hpp"
#include "product/application/localization_runtime.hpp"
#include "product/application/security_policy.hpp"
#include "product/application/state_migration.hpp"
#include "product/application/resource_resolver.hpp"
#include "product/application/action_registry.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x);return 1;}}while(false)
using namespace postlain::product;
int main(){
 [[maybe_unused]] const uint64_t required=kCapHierarchicalModules|kCapExtensionSlots|kCapVersionedServices|kCapTypedEvents|kCapPresentationLayout|kCapRichTypography|kCapVisualMaterials|kCapMotionTimeline|kCapModuleResources|kCapThemeRuntime|kCapAudioHaptics|kCapMediaPlayback|kCapScopedStorage|kCapSecureStorage|kCapNetworkRuntime|kCapIdentitySession|kCapSystemEvents|kCapRuntimeBudgets|kCapStateMigration|kCapHotComposition|kCapLocalization|kCapDiagnostics|kCapFilePicker|kCapPackageLaunch|kCapNotifications|kCapAudioFocus|kCapControllerHaptics|kCapModuleMessaging;
 CHECK(HostCapabilityManifest::supports(required));
 ModuleComposition composition;PlatformEventBus events;BudgetTree budgets;ThemeRuntime theme;MotionRuntime motion;MediaRuntime media;ModuleBus bus;RouteRegistry routes;HotComposition hot;LocalizationRuntime locale;ResourceResolver resources;ActionRegistry actions(HostCapabilityManifest::kCapabilities);ScopedStorage storage("/tmp/postlain");
 CHECK(ModuleSecurityPolicy::authorize(HostCapabilityManifest::kCapabilities,required)==PLF_OK);
 CHECK(events.publish(SystemEvent::Module)==PLF_OK);
 CHECK(budgets.assign("root","",{1024,1024,4096,1000,1000,1000,16667})==PLF_OK);
 CHECK(theme.activate("theme",1,{{"color",ThemeValueKind::Color,0xff,0,{}}})==PLF_OK);
 CHECK(motion.define({"fade",MotionProperty::Opacity,MotionCurve::Linear,false,{{0,0},{1,1}}})==PLF_OK);
 [[maybe_unused]] uint64_t media_id=0;CHECK(media.open({"media","module://media/a",MediaKind::Audio,false,false},1,media_id)==PLF_OK);
 CHECK(bus.send({0,0,ModuleMessageKind::Event,"a","","ready",""})==PLF_OK);
 CHECK(routes.publish({"home","home://",1,0})==PLF_OK);
 CHECK(hot.begin("home",1,2,true)==PLF_OK);
 CHECK(locale.add({"vi","x","Tiếng Việt"})==PLF_OK);
 std::string p;CHECK(storage.resolve({"home","x",ResourceScheme::Module,1},p)==PLF_OK);
 [[maybe_unused]] uint64_t handle=0;CHECK(actions.request(HostAction::Haptic,kCapControllerHaptics,1,handle)==PLF_OK);
 return 0;
}