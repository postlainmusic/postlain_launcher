#include "product/application/distribution_runtime.hpp"
namespace postlain::product {
static bool safe_component(const std::string&s){if(s.empty()||s.size()>128||s=="."||s==".."||s.find('/')!=std::string::npos||s.find('\\')!=std::string::npos)return false;for(unsigned char c:s)if(c<0x20)return false;return true;}
plf_status DistributionRuntime::begin(const ArtifactSpec&s,uint64_t abi,const std::string&root)noexcept{if(!safe_component(s.id)||!safe_component(s.target_directory)||root.empty()||!s.version||!s.byte_size||!s.digest||abi<s.minimum_abi)return PLF_INVALID_ARGUMENT;try{expected_size_=s.byte_size;expected_digest_=s.digest;expected_sha256_=s.sha256;kind_=s.kind;record_={s.id,root+"/Updates/"+s.id+".part",root+"/"+s.target_directory+"/"+s.id,root+"/"+s.target_directory+"/.previous-"+s.id,s.version,InstallPhase::Staging,false};if(s.kind==ArtifactKind::Apk){record_.active_path.clear();record_.previous_path.clear();}}catch(...){return PLF_OUT_OF_MEMORY;}return PLF_OK;}
plf_status DistributionRuntime::verified(uint64_t size,uint64_t digest,bool sig)noexcept{if(record_.phase!=InstallPhase::Staging||!expected_sha256_.empty())return PLF_INVALID_STATE;if(!sig||size!=expected_size_||digest!=expected_digest_){record_.phase=InstallPhase::Failed;return PLF_INVALID_STATE;}record_.phase=InstallPhase::Verified;return PLF_OK;}
plf_status DistributionRuntime::verified_sha256(uint64_t size,const std::string& digest,bool sig)noexcept{
 if(record_.phase!=InstallPhase::Staging)return PLF_INVALID_STATE;
 const bool shape=expected_sha256_.size()==64&&expected_sha256_.find_first_not_of("0123456789abcdef")==std::string::npos;
 if(!sig||!shape||size!=expected_size_||digest!=expected_sha256_){record_.phase=InstallPhase::Failed;return PLF_INVALID_STATE;}
 record_.phase=InstallPhase::Verified;return PLF_OK;
}
plf_status DistributionRuntime::activated(bool ok)noexcept{if(record_.phase!=InstallPhase::Verified)return PLF_INVALID_STATE;if(!ok){record_.phase=InstallPhase::Failed;return PLF_INTERNAL_ERROR;}if(record_.active_path.empty()){record_.phase=InstallPhase::AwaitingOsInstall;return PLF_OK;}record_.phase=InstallPhase::Activated;record_.rollback_available=true;return PLF_OK;}
plf_status DistributionRuntime::rollback(bool ok)noexcept{if(record_.phase!=InstallPhase::Activated||!record_.rollback_available)return PLF_INVALID_STATE;if(!ok){record_.phase=InstallPhase::Failed;return PLF_INTERNAL_ERROR;}record_.rollback_available=false;return PLF_OK;}
}
