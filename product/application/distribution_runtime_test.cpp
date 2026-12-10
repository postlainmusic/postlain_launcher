#include "product/application/distribution_runtime.hpp"
int main(){
 using namespace postlain::product;
 DistributionRuntime r;ArtifactSpec s{};s.id="theme.default";s.object_key="themes/theme.default";s.target_directory="Themes";s.version=2;s.byte_size=100;s.digest=99;s.minimum_abi=1;s.kind=ArtifactKind::Data;s.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 if(r.begin(s,1,"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata")!=PLF_OK)return 1;
 if(r.verified_sha256(100,s.sha256,true)!=PLF_OK)return 2;
 if(r.activated(true)!=PLF_OK||r.record().phase!=InstallPhase::Activated||!r.record().rollback_available)return 3;
 if(r.rollback(true)!=PLF_OK)return 4;
 DistributionRuntime a;ArtifactSpec apk{};apk.id="postlain.apk";apk.object_key="apk/postlain.apk";apk.target_directory="Updates";apk.version=3;apk.byte_size=200;apk.digest=88;apk.minimum_abi=1;apk.kind=ArtifactKind::Apk;apk.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 if(a.begin(apk,1,"/root")!=PLF_OK||a.verified_sha256(200,apk.sha256,true)!=PLF_OK||
    a.activated(true)!=PLF_OK||a.record().phase!=InstallPhase::AwaitingOsInstall)return 5;
 DistributionRuntime weak;ArtifactSpec missing=apk;missing.sha256.clear();
 if(weak.begin(missing,1,"/root")!=PLF_OK||weak.verified_sha256(200,"",true)==PLF_OK)return 6;
 return 0;
}
