#include "product/application/distribution_transaction.hpp"
#include "platform/adapters/android/postlain_android_adapter.h"

int main() {
    using namespace postlain::product;
    plp_android_state state{};
    if (plp_android_state_initialize(&state) != PLF_OK) return 1;
    plp_adapter_v1 adapter{};
    adapter.struct_size = sizeof(adapter);
    if (plp_android_adapter_make(&state, &adapter) != PLF_OK) return 2;

    ApplicationContext app;
    ModuleManager manager;
    ModuleRuntime runtime;
    if (app.bootstrap(adapter) != PLF_OK) return 3;
    if (runtime.initialize(app, manager) != PLF_OK) return 4;

    ArtifactSpec module{};module.id="theme.engine";module.object_key="modules/theme.engine";module.target_directory="Modules";
    module.version=0x0000000100000001ULL;module.byte_size=128;module.digest=77;module.minimum_abi=1;module.kind=ArtifactKind::Executable;
    module.capabilities=0x2;module.optional_capabilities=0x4;module.generation=7;module.state_schema=2;module.minimum_state_schema=1;
    module.budget={1024,2048,4096,100,100,10};module.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    runtime.set_host_capabilities(0x1);
    ArtifactSpec incompatible=module;incompatible.id="theme.incompatible";
    DistributionTransaction incompatible_tx(&runtime);
    if(incompatible_tx.begin(incompatible,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata")!=PLF_OK)return 18;
    if(incompatible_tx.commit_verified_sha256(128,incompatible.sha256,true,true)!=PLF_OK)return 19;
    if(incompatible_tx.activate()!=PLF_INCOMPATIBLE_SERVICE)return 20;
    incompatible_tx.reset();
    runtime.set_host_capabilities(0x3);
    DistributionTransaction transaction(&runtime);
    // A failed verification must be explicitly abortable and leave no stale transaction state.
    ArtifactSpec bad=module;bad.id="theme.bad";
    if(transaction.begin(bad,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata") != PLF_OK) return 14;
    if(transaction.commit_verified_sha256(127,bad.sha256,true,true) == PLF_OK) return 15;
    if(transaction.begin(module,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata") == PLF_OK) return 17;
    transaction.reset();
    if(transaction.record().phase != InstallPhase::Idle || transaction.expected_size()!=0) return 16;
    if (transaction.begin(module,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata") != PLF_OK) return 5;
    if (transaction.commit_verified_sha256(128,module.sha256,true,true) != PLF_OK) return 6;
    if (transaction.activate() != PLF_OK) return 7;
    if(transaction.confirm_healthy()!=PLF_OK)return 22;
    if (manager.modules().size()!=1 || manager.modules()[0].state!=ModuleState::Active) return 8;
    if(manager.modules()[0].generation!=7 || manager.modules()[0].budget.vram_bytes!=2048 || manager.modules()[0].last_known_good_generation!=7) return 21;
    if (runtime.stop(module.id,10) != PLF_OK) return 9;
    if (runtime.unregister_downloaded(module.id) != PLF_OK) return 10;
    if (!manager.modules().empty()) return 11;
    if (runtime.shutdown() != PLF_OK) return 12;
    if (app.shutdown(50) != PLF_OK) return 13;
    return 0;
}
