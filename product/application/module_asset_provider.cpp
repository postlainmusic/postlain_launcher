#include "product/application/module_asset_provider.hpp"
#include <limits>
#include <new>
namespace postlain::product {
const ManagedModule* ModuleAssetProvider::module(std::string_view id)const noexcept{if(!modules_)return nullptr;for(const auto&m:modules_->modules())if(m.id==id)return &m;return nullptr;}
std::string ModuleAssetProvider::uri(std::string_view id,std::string_view path){return "module://"+std::string(id)+"/"+std::string(path);}
plf_status ModuleAssetProvider::publish(ModuleImageAsset a,std::string_view verified)noexcept{
 if(!resolver_||a.module_id.empty()||a.path.empty()||a.path.front()=='/'||a.path.find("..")!=std::string::npos||a.sha256.size()!=64||verified!=a.sha256||!a.revision)return PLF_INVALID_ARGUMENT;
 const auto*m=module(a.module_id);if(!m||m->state==ModuleState::Quarantined)return PLF_NOT_FOUND;
 const uint64_t bytes=uint64_t(a.width)*uint64_t(a.height)*4ull;if(!a.width||!a.height||bytes>std::numeric_limits<size_t>::max()||a.rgba8.size()!=static_cast<size_t>(bytes))return PLF_INVALID_ARGUMENT;
 uint64_t used=0,old=0;for(const auto&u:usage_)if(u.module_id==a.module_id){used+=u.bytes;if(u.path==a.path)old=u.bytes;}
 if(used<old||bytes>std::numeric_limits<uint64_t>::max()-(used-old))return PLF_OUT_OF_MEMORY;
 const uint64_t next=used-old+bytes;
 if(m->budget.storage_bytes&&next>m->budget.storage_bytes)return PLF_QUEUE_FULL;
 if(m->budget.ram_bytes&&next>m->budget.ram_bytes)return PLF_OUT_OF_MEMORY;
 try{
  auto st=resolver_->provide_image(uri(a.module_id,a.path),a.width,a.height,std::move(a.rgba8),a.revision);if(st!=PLF_OK)return st;
  for(auto&u:usage_)if(u.module_id==a.module_id&&u.path==a.path){u.bytes=bytes;return PLF_OK;}
  usage_.push_back({a.module_id,a.path,bytes});return PLF_OK;
 }catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
}
void ModuleAssetProvider::invalidate_module(std::string_view id)noexcept{
 if(!resolver_)return;
 const std::string prefix="module://"+std::string(id)+"/";resolver_->invalidate_prefix(prefix);
 for(auto it=usage_.begin();it!=usage_.end();)if(it->module_id==id)it=usage_.erase(it);else ++it;
}
}
