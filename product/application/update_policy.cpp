#include "product/application/update_policy.hpp"
namespace postlain::product {
plf_status UpdatePolicy::plan(pfed_catalog* c,const pfed_trust& trust,plf_string_view id,uint64_t current,uint64_t abi,pfed_install_plan& out) const noexcept{
 const auto* api=pfed_get_api(PFED_ABI_MAJOR,PFED_ABI_MINOR);if(!api||!c)return PLF_INVALID_STATE;
 pfed_package p{};p.struct_size=sizeof(p);auto st=api->inspect(c,id,&p);if(st!=PLF_OK)return st;
 if(!accepts(p))return PLF_INVALID_STATE;
 out={};out.struct_size=sizeof(out);return api->plan(c,id,current,abi,&trust,&out);
}
} // namespace postlain::product
