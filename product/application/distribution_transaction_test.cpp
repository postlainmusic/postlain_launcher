#include "product/application/distribution_transaction.hpp"
#include "platform/adapters/android/postlain_android_adapter.h"
#include <cstdio>

int main() {
    using namespace postlain::product;
    plp_android_state state{};
    if (plp_android_state_initialize(&state) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 1 status checkpoint\\n");return 1;}while(false);
    plp_adapter_v1 adapter{};
    adapter.struct_size = sizeof(adapter);
    if (plp_android_adapter_make(&state, &adapter) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 2 status checkpoint\\n");return 2;}while(false);

    ApplicationContext app;
    ModuleManager manager;
    ModuleRuntime runtime;
    if (app.bootstrap(adapter) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 3 status checkpoint\\n");return 3;}while(false);
    if (runtime.initialize(app, manager) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 4 status checkpoint\\n");return 4;}while(false);

    ArtifactSpec module{};module.id="theme.engine";module.object_key="modules/theme.engine";module.target_directory="Modules";
    module.version=0x0000000100000001ULL;module.byte_size=128;module.digest=77;module.minimum_abi=1;module.kind=ArtifactKind::Executable;
    module.capabilities=0x2;module.optional_capabilities=0x4;module.generation=7;module.state_schema=2;module.minimum_state_schema=1;
    module.budget={1024,2048,4096,100,100,10};module.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    plc_capability_snapshot observed{};observed.struct_size=sizeof(observed);observed.generation=1;
    observed.known=0x3;observed.hardware=0x3;observed.os_supported=0x3;observed.permitted=0x1;observed.runtime_available=0x3;
    if(plp_android_state_update(&state,&observed)!=PLF_OK||app.refresh_capabilities()!=PLF_OK)return 23;
    runtime.set_host_capabilities(0x1);
    ArtifactSpec incompatible=module;incompatible.id="theme.incompatible";
    DistributionTransaction incompatible_tx(&runtime);
    if(incompatible_tx.begin(incompatible,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata")!=PLF_OK)do{std::fprintf(stderr,"distribution_transaction failure 18 status checkpoint\\n");return 18;}while(false);
    if(incompatible_tx.commit_verified_sha256(128,incompatible.sha256,true,true)!=PLF_OK)do{std::fprintf(stderr,"distribution_transaction failure 19 status checkpoint\\n");return 19;}while(false);
    if(incompatible_tx.activate()!=PLF_INCOMPATIBLE_SERVICE)do{std::fprintf(stderr,"distribution_transaction failure 20 status checkpoint\\n");return 20;}while(false);
    incompatible_tx.reset();
    observed.generation=2;observed.permitted=0x3;
    if(plp_android_state_update(&state,&observed)!=PLF_OK||app.refresh_capabilities()!=PLF_OK)return 24;
    runtime.set_host_capabilities(0x3);
    DistributionTransaction transaction(&runtime);
    // A failed verification must be explicitly abortable and leave no stale transaction state.
    ArtifactSpec bad=module;bad.id="theme.bad";
    if(transaction.begin(bad,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata") != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 14 status checkpoint\\n");return 14;}while(false);
    if(transaction.commit_verified_sha256(127,bad.sha256,true,true) == PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 15 status checkpoint\\n");return 15;}while(false);
    if(transaction.begin(module,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata") == PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 17 status checkpoint\\n");return 17;}while(false);
    transaction.reset();
    if(transaction.record().phase != InstallPhase::Idle || transaction.expected_size()!=0) do{std::fprintf(stderr,"distribution_transaction failure 16 status checkpoint\\n");return 16;}while(false);
    if (transaction.begin(module,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata") != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 5 status checkpoint\\n");return 5;}while(false);
    if (transaction.commit_verified_sha256(128,module.sha256,true,true) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 6 status checkpoint\\n");return 6;}while(false);
    if (transaction.activate() != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 7 status checkpoint\\n");return 7;}while(false);
    if(transaction.confirm_healthy()!=PLF_OK)do{std::fprintf(stderr,"distribution_transaction failure 22 status checkpoint\\n");return 22;}while(false);
    if (manager.modules().size()!=1 || manager.modules()[0].state!=ModuleState::Active) do{std::fprintf(stderr,"distribution_transaction failure 8 status checkpoint\\n");return 8;}while(false);
    if(manager.modules()[0].generation!=7 || manager.modules()[0].budget.vram_bytes!=2048 || manager.modules()[0].last_known_good_generation!=7) do{std::fprintf(stderr,"distribution_transaction failure 21 status checkpoint\\n");return 21;}while(false);
    if (runtime.stop(module.id,10) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 9 status checkpoint\\n");return 9;}while(false);
    if (runtime.unregister_downloaded(module.id) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 10 status checkpoint\\n");return 10;}while(false);
    if (!manager.modules().empty()) do{std::fprintf(stderr,"distribution_transaction failure 11 status checkpoint\\n");return 11;}while(false);
    if (runtime.shutdown() != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 12 status checkpoint\\n");return 12;}while(false);
    if (app.shutdown(50) != PLF_OK) do{std::fprintf(stderr,"distribution_transaction failure 13 status checkpoint\\n");return 13;}while(false);
    do{std::fprintf(stderr,"distribution_transaction failure 0 status checkpoint\\n");return 0;}while(false);
}
