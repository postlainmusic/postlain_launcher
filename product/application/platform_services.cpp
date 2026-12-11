#include "product/application/platform_services.hpp"
#include <algorithm>
namespace postlain::product {
static bool safe(std::string_view s){return !s.empty()&&s.front()!='/'&&s.find("..")==std::string_view::npos&&s.find('\\')==std::string_view::npos;}
plf_status ScopedStorage::resolve(const ScopedPath&s,std::string&out)const noexcept{if(root_.empty()||s.module.empty()||!safe(s.module)||!safe(s.path))return PLF_INVALID_ARGUMENT;try{const char*ns=s.scheme==ResourceScheme::Cache?"cache":s.scheme==ResourceScheme::Shared?"shared":s.scheme==ResourceScheme::Theme?"themes":s.scheme==ResourceScheme::User?"user":s.scheme==ResourceScheme::System?"system":"modules";out=root_+"/"+ns+"/"+s.module+"/"+s.path;return PLF_OK;}catch(...){return PLF_OUT_OF_MEMORY;}}
plf_status NetworkBroker::admit(const NetworkRequest&r,NetworkTicket&out)noexcept{if(r.module.empty()||r.url.rfind("https://",0)!=0||!r.timeout_ms||!r.max_bytes)return PLF_INVALID_ARGUMENT;out={next_++,false};return PLF_OK;}
plf_status NetworkBroker::cancel(NetworkTicket&t)noexcept{if(!t.id)return PLF_INVALID_ARGUMENT;t.cancelled=true;return PLF_OK;}
plf_status PlatformEventBus::publish(SystemEvent t,int64_t v){if(q_.size()>=kMax)q_.erase(q_.begin());try{q_.push_back({++seq_,t,v});return PLF_OK;}catch(...){return PLF_OUT_OF_MEMORY;}}
bool PlatformEventBus::poll(PlatformEvent&o)noexcept{if(q_.empty())return false;o=q_.front();q_.erase(q_.begin());return true;}
plf_status BudgetTree::assign(std::string m,std::string p,RuntimeBudget b){if(m.empty()||b.cpu_permille>1000||b.gpu_permille>1000||b.background_permille>1000)return PLF_INVALID_ARGUMENT;if(!p.empty()){const RuntimeBudget*pb=get(p);if(!pb)return PLF_NOT_FOUND;if((pb->ram_bytes&&b.ram_bytes>pb->ram_bytes)||(pb->vram_bytes&&b.vram_bytes>pb->vram_bytes)||(pb->storage_bytes&&b.storage_bytes>pb->storage_bytes)||b.cpu_permille>pb->cpu_permille||b.gpu_permille>pb->gpu_permille)return PLF_INVALID_ARGUMENT;}for(auto&x:entries_)if(x.module==m){x.parent=std::move(p);x.budget=b;return PLF_OK;}entries_.push_back({std::move(m),std::move(p),b});return PLF_OK;}
const RuntimeBudget* BudgetTree::get(std::string_view m)const noexcept{for(const auto&x:entries_)if(x.module==m)return &x.budget;return nullptr;}
}
