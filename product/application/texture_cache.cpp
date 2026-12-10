#include "product/application/texture_cache.hpp"
#include <algorithm>
#include <new>
namespace postlain::product {
plf_status TextureCache::bind(std::string_view uri,uint64_t revision,uint64_t& id,bool& upload)noexcept{
 if(uri.empty()||uri.size()>256||revision==0)return PLF_INVALID_ARGUMENT;
 for(auto&e:entries_)if(e.uri==uri){id=e.texture_id;upload=e.revision!=revision;e.revision=revision;return PLF_OK;}
 if(entries_.size()>=max_entries_)return PLF_QUEUE_FULL;
 try{TextureBinding e;e.uri.assign(uri.data(),uri.size());e.revision=revision;e.texture_id=next_id_++;id=e.texture_id;upload=true;entries_.push_back(std::move(e));return PLF_OK;}catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
}
void TextureCache::invalidate(std::string_view uri)noexcept{entries_.erase(std::remove_if(entries_.begin(),entries_.end(),[&](const TextureBinding&e){return e.uri==uri;}),entries_.end());}
}
