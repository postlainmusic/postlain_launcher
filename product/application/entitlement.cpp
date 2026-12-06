#include "product/application/entitlement.hpp"
namespace postlain::product {
plf_status OfflineEntitlement::initialize(const pfet_provider& p) noexcept{reset();api_=pfet_get_api(PFET_ABI_MAJOR,PFET_ABI_MINOR);if(!api_)return PLF_INCOMPATIBLE_SERVICE;return api_->create(&p,&trust_);}
void OfflineEntitlement::reset() noexcept{if(trust_&&api_)api_->destroy_checked(&trust_);trust_=nullptr;api_=nullptr;}
plf_status OfflineEntitlement::accept_session(const uint8_t* b,size_t n,uint64_t now) noexcept{if(!trust_)return PLF_INVALID_STATE;return api_->accept(trust_,b,n,PFET_KIND_SESSION,now);}
plf_status OfflineEntitlement::accept_lease(const uint8_t* b,size_t n,uint64_t now) noexcept{if(!trust_)return PLF_INVALID_STATE;return api_->accept(trust_,b,n,PFET_KIND_ENTITLEMENT,now);}
plf_status OfflineEntitlement::available(uint64_t now,bool& out) noexcept{if(!trust_)return PLF_INVALID_STATE;uint32_t v=0;const auto st=api_->offline_available(trust_,now,&v);if(st==PLF_OK)out=v!=0;return st;}
} // namespace postlain::product
