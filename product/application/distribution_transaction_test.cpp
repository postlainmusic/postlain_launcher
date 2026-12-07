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

    ArtifactSpec module{"theme.engine","modules/theme.engine","Modules",
        0x0000000100000001ULL,128,77,1,ArtifactKind::Executable};
    module.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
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
    if (manager.modules().size()!=1 || manager.modules()[0].state!=ModuleState::Active) return 8;
    if (runtime.stop(module.id,10) != PLF_OK) return 9;
    if (runtime.unregister_downloaded(module.id) != PLF_OK) return 10;
    if (!manager.modules().empty()) return 11;
    if (runtime.shutdown() != PLF_OK) return 12;
    if (app.shutdown(50) != PLF_OK) return 13;
    return 0;
}
