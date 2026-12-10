#include "product/application/distribution_runtime.hpp"
int main(){
 using namespace postlain::product;
 DistributionRuntime r;ArtifactSpec s{"theme.default","themes/theme.default","Themes",2,100,99,1,ArtifactKind::Data,0,0,0,0,0,0,{},
     "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"};
 if(r.begin(s,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata")!=PLF_OK)return 1;
 if(r.verified_sha256(100,s.sha256,true)!=PLF_OK)return 2;
 if(r.activated(true)!=PLF_OK||r.record().phase!=InstallPhase::Activated||!r.record().rollback_available)return 3;
 if(r.rollback(true)!=PLF_OK)return 4;
 DistributionRuntime a;ArtifactSpec apk{"postlain.apk","apk/postlain.apk","Updates",3,200,88,1,ArtifactKind::Apk,0,0,0,0,0,0,{},
     "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"};
 if(a.begin(apk,1,"/root")!=PLF_OK||a.verified_sha256(200,apk.sha256,true)!=PLF_OK||
    a.activated(true)!=PLF_OK||a.record().phase!=InstallPhase::AwaitingOsInstall)return 5;
 DistributionRuntime weak;ArtifactSpec missing=apk;missing.sha256.clear();
 if(weak.begin(missing,1,"/root")!=PLF_OK||weak.verified_sha256(200,"",true)==PLF_OK)return 6;
 return 0;
}
