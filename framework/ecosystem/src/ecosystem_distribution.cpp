#include "framework/ecosystem/abi/postlain_ecosystem_distribution.h"
#include <array>
#include <atomic>
#include <cstring>
#include <new>
#include <utility>
struct pfed_catalog {
 struct entry {
  pfed_package data{};
  char id[PFED_MAX_NAME+1]{};
  char issuer[PFED_MAX_NAME+1]{};
  char signature[129]{};
  bool signed_valid=false;
 };
 std::array<entry,PFED_MAX_PACKAGES> packages{};
 std::atomic_flag gate=ATOMIC_FLAG_INIT;
 uint64_t brand=0;
};
namespace {
template<typename F> plf_status with(pfed_catalog* x,F&& fn) noexcept {
 if(!x)return PLF_INVALID_ARGUMENT;
 if(x->gate.test_and_set(std::memory_order_acquire))return PLF_INVALID_STATE;
 plf_status r=PLF_INTERNAL_ERROR;try{r=std::forward<F>(fn)();}
 catch(...){r=PLF_INTERNAL_ERROR;}
 x->gate.clear(std::memory_order_release);return r;
}
bool valid(plf_string_view s) noexcept {
 if(!s.data||!s.size||s.size>PFED_MAX_NAME)return false;
 for(size_t i=0;i<s.size;++i){
  const unsigned char c=static_cast<unsigned char>(s.data[i]);
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
       (c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'))return false;
 }
 return true;
}
pfed_catalog::entry* find(pfed_catalog* c,plf_string_view id) noexcept {
 for(auto& e:c->packages)
  if(e.data.version&&e.data.id.size==id.size&&
     !std::memcmp(e.id,id.data,id.size))return &e;
 return nullptr;
}
plf_status create(uint64_t brand,pfed_catalog** out) noexcept {
 if(!out)return PLF_INVALID_ARGUMENT;
 *out=nullptr;
 if(!brand)return PLF_INVALID_ARGUMENT;
 auto* c=new(std::nothrow)pfed_catalog();
 if(!c)return PLF_OUT_OF_MEMORY;
 c->brand=brand;*out=c;return PLF_OK;
}
plf_status destroy(pfed_catalog** out) noexcept {
 if(!out||!*out)return PLF_INVALID_ARGUMENT;
 auto* c=*out;if(c->gate.test_and_set(std::memory_order_acquire))
  return PLF_INVALID_STATE;
 delete c;*out=nullptr;return PLF_OK;
}
plf_status register_signed(pfed_catalog* c,const pfed_package* p,
    const uint8_t* signed_bytes,size_t n,const pfed_trust* trust) noexcept {
 return with(c,[&]() -> plf_status {
  if(!p||p->struct_size!=sizeof(*p)||p->flags||!valid(p->id)||
     !valid(p->issuer)||!signed_bytes||n<64||n>65536||!p->version||
     !p->hash||!p->byte_size||!p->signature.data||!p->signature.size||p->signature.size>128||p->kind<PFED_TYPE_THEME||
     p->kind>PFED_TYPE_UPDATE||
     p->channel<PFED_CHANNEL_STABLE||p->channel>PFED_CHANNEL_EXPERIMENTAL||
     !trust||trust->struct_size!=sizeof(*trust)||trust->strict_signature!=1||
     !trust->verify||!trust->owner_approval)
      return PLF_INVALID_ARGUMENT;
  /* Only POSTLAIN can issue Theme, no community marketplace. */
  constexpr char owner[]="postlain";
  if(p->kind==PFED_TYPE_THEME &&
     (p->issuer.size!=sizeof(owner)-1 ||
      std::memcmp(p->issuer.data,owner,sizeof(owner)-1)||
      p->protected_brand_id!=c->brand))return PLF_INVALID_STATE;
  if(find(c,p->id))return PLF_ALREADY_EXISTS;
  if((p->capabilities&~trust->allowed_capabilities)!=0)
    return PLF_INVALID_STATE;
  const auto checked=trust->verify(trust->user,signed_bytes,n,p);
  if(checked!=PLF_OK)return checked;
  for(auto& e:c->packages)if(!e.data.version){
   std::memcpy(e.id,p->id.data,p->id.size);
   std::memcpy(e.issuer,p->issuer.data,p->issuer.size);
   std::memcpy(e.signature,p->signature.data,p->signature.size);
   e.data=*p;e.data.id={e.id,p->id.size};
   e.data.issuer={e.issuer,p->issuer.size};e.data.signature={e.signature,p->signature.size};
   e.signed_valid=true;return PLF_OK;
  }
  return PLF_QUEUE_FULL;
 });
}
plf_status inspect(pfed_catalog* c,plf_string_view id,pfed_package* out) noexcept {
 return with(c,[&]() -> plf_status {
  if(!valid(id)||!out||out->struct_size!=sizeof(*out))return PLF_INVALID_ARGUMENT;
  auto* e=find(c,id);if(!e)return PLF_NOT_FOUND;
  *out=e->data;return PLF_OK;
 });
}
plf_status plan(pfed_catalog* c,plf_string_view id,uint64_t current,
    uint64_t abi,const pfed_trust* trust,pfed_install_plan* out) noexcept {
 return with(c,[&]() -> plf_status {
  if(!valid(id)||!out||out->struct_size!=sizeof(*out)||!trust||
     trust->struct_size!=sizeof(*trust))return PLF_INVALID_ARGUMENT;
  auto* e=find(c,id);if(!e||!e->signed_valid)return PLF_NOT_FOUND;
  const bool allowed=e->data.version>current &&
      abi>=e->data.minimum_abi&&trust->owner_approval &&
      trust->host_permission &&
      (e->data.capabilities&~trust->allowed_capabilities)==0;
  *out={sizeof(*out),allowed?1u:0u,
        e->data.kind==PFED_TYPE_UPDATE?1u:0u,
        e->data.kind==PFED_TYPE_UPDATE?0u:1u,
        e->data.version,e->data.byte_size,e->data.capabilities};
  return PLF_OK;
 });
}
plf_status unregister_checked(pfed_catalog* c,plf_string_view id,
                              uint32_t busy) noexcept {
 return with(c,[&]() -> plf_status {
  if(!valid(id)||busy>1)return PLF_INVALID_ARGUMENT;
  if(busy)return PLF_INVALID_STATE;
  auto* e=find(c,id);if(!e)return PLF_NOT_FOUND;
  *e=pfed_catalog::entry{};return PLF_OK;
 });
}
const pfed_api_v1 api{sizeof(pfed_api_v1),PFED_ABI_MAJOR,PFED_ABI_MINOR,
 create,destroy,register_signed,inspect,plan,unregister_checked};
}
extern "C" const pfed_api_v1* pfed_get_api(uint32_t a,uint32_t b){
 return a==PFED_ABI_MAJOR&&b<=PFED_ABI_MINOR?&api:nullptr;
}
