#include "product/application/resource_resolver.hpp"
#include <algorithm>
#include <limits>
#include <new>
namespace postlain::product {
size_t ResourceResolver::bytes()const noexcept{size_t n=0;for(const auto&e:entries_)n+=e.image.rgba8.size();return n;}
void ResourceResolver::trim()noexcept{while(bytes()>byte_budget_&&!entries_.empty()){auto it=std::min_element(entries_.begin(),entries_.end(),[](const Entry&a,const Entry&b){return a.last_use<b.last_use;});entries_.erase(it);}}
plf_status ResourceResolver::provide_image(std::string uri,uint32_t w,uint32_t h,std::vector<uint8_t> rgba,uint64_t revision)noexcept{
 if(uri.empty()||uri.size()>256||!w||!h||w>4096||h>4096||revision==0)return PLF_INVALID_ARGUMENT;
 const uint64_t expected=uint64_t(w)*uint64_t(h)*4ull;if(expected>std::numeric_limits<size_t>::max()||rgba.size()!=static_cast<size_t>(expected)||rgba.size()>byte_budget_)return PLF_INVALID_ARGUMENT;
 try{for(auto&e:entries_)if(e.uri==uri){e.image={revision,w,h,std::move(rgba)};e.last_use=++clock_;trim();return PLF_OK;}entries_.push_back({std::move(uri),{revision,w,h,std::move(rgba)},++clock_});trim();return PLF_OK;}catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
}
const ResourceImage* ResourceResolver::resolve_image(std::string_view uri)noexcept{for(auto&e:entries_)if(e.uri==uri){e.last_use=++clock_;return &e.image;}return nullptr;}
void ResourceResolver::invalidate(std::string_view uri)noexcept{entries_.erase(std::remove_if(entries_.begin(),entries_.end(),[&](const Entry&e){return e.uri==uri;}),entries_.end());}\nvoid ResourceResolver::invalidate_prefix(std::string_view prefix)noexcept{entries_.erase(std::remove_if(entries_.begin(),entries_.end(),[&](const Entry&e){return e.uri.size()>=prefix.size()&&e.uri.compare(0,prefix.size(),prefix)==0;}),entries_.end());}
}
