#include "product/application/distribution_transaction.hpp"
#include "product/application/application_context.hpp"
int main(){
 using namespace postlain::product;
 ApplicationContext app;ModuleManager manager;ModuleRuntime runtime;
 if(app.initialize()!=PLF_OK)return 1;
 if(runtime.initialize(app,manager)!=PLF_OK)return 2;
 ArtifactSpec mod{"theme.engine","modules/theme.engine","Modules",0x0000000100000001ULL,128,77,1,ArtifactKind::Executable};
 DistributionTransaction tx(&runtime);
 if(tx.begin(mod,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata")!=PLF_OK)return 3;
 if(tx.commit_verified(128,77,true,true)!=PLF_OK)return 4;
 if(tx.activate()!=PLF_OK)return 5;
 if(manager.modules().size()!=1||manager.modules()[0].state!=ModuleState::Active)return 6;
 if(runtime.stop(mod.id,10)!=PLF_OK)return 7;
 return 0;
}
