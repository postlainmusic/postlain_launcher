#include "product/application/module_bus.hpp"
namespace postlain::product {
plf_status ModuleBus::send(ModuleMessage m){if(m.source.empty()||m.topic.empty())return PLF_INVALID_ARGUMENT;if(q_.size()>=kMax)return PLF_QUEUE_FULL;m.id=next_++;try{q_.push_back(std::move(m));return PLF_OK;}catch(...){return PLF_OUT_OF_MEMORY;}}
bool ModuleBus::receive(std::string_view target,ModuleMessage&o)noexcept{for(auto i=q_.begin();i!=q_.end();++i)if(i->target.empty()||i->target==target){o=*i;q_.erase(i);return true;}return false;}
plf_status RouteRegistry::publish(Route r){if(r.owner.empty()||r.pattern.empty()||!r.abi_major)return PLF_INVALID_ARGUMENT;for(const auto&x:routes_)if(x.pattern==r.pattern)return PLF_ALREADY_EXISTS;routes_.push_back(std::move(r));return PLF_OK;}
plf_status RouteRegistry::unpublish(std::string_view owner)noexcept{bool any=false;for(auto i=routes_.begin();i!=routes_.end();)if(i->owner==owner){i=routes_.erase(i);any=true;}else ++i;return any?PLF_OK:PLF_NOT_FOUND;}
const Route* RouteRegistry::resolve(std::string_view uri)const noexcept{const Route*best=nullptr;size_t n=0;for(const auto&r:routes_)if(uri.rfind(r.pattern,0)==0&&r.pattern.size()>n){best=&r;n=r.pattern.size();}return best;}
}
