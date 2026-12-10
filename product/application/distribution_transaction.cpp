#include "product/application/distribution_transaction.hpp"
namespace postlain::product {
plf_status DistributionTransaction::begin(const ArtifactSpec&s,uint64_t abi,const std::string&root)noexcept{
 if(distribution_.record().phase!=InstallPhase::Idle)return PLF_INVALID_STATE;
 artifact_=s;return distribution_.begin(s,abi,root);
}
plf_status DistributionTransaction::commit_verified_sha256(uint64_t size,const std::string& digest,bool signature_valid,bool atomic_swap_ok)noexcept{
 auto st=distribution_.verified_sha256(size,digest,signature_valid);if(st!=PLF_OK)return st;
 return distribution_.activated(atomic_swap_ok);
}
plf_status DistributionTransaction::activate()noexcept{
 if(distribution_.record().phase!=InstallPhase::Activated)return PLF_INVALID_STATE;
 if(artifact_.kind!=ArtifactKind::Executable)return PLF_OK;
 if(!modules_)return PLF_INVALID_STATE;
 auto st=modules_->register_downloaded(artifact_);if(st!=PLF_OK){(void)distribution_.rollback(true);return st;}
 st=modules_->activate(artifact_.id);if(st!=PLF_OK){const auto cleanup=modules_->unregister_downloaded(artifact_.id);(void)distribution_.rollback(cleanup==PLF_OK);return st;}
 st=modules_->mark_rollback_available(artifact_.id,distribution_.record().rollback_available);
 if(st!=PLF_OK){(void)modules_->stop(artifact_.id,50);(void)modules_->unregister_downloaded(artifact_.id);(void)distribution_.rollback(true);return st;}
 return PLF_OK;
}
plf_status DistributionTransaction::confirm_healthy()noexcept{
 if(artifact_.kind!=ArtifactKind::Executable||!modules_||distribution_.record().phase!=InstallPhase::Activated)return PLF_INVALID_STATE;
 auto st=modules_->confirm_healthy(artifact_.id);if(st!=PLF_OK)return st;
 return PLF_OK;
}
plf_status DistributionTransaction::rollback(bool ok)noexcept{return distribution_.rollback(ok);}
void DistributionTransaction::reset()noexcept{
 distribution_=DistributionRuntime{};
 artifact_=ArtifactSpec{};
}
}
