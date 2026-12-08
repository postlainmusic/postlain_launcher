#include "product/application/module_manager.hpp"
namespace postlain::product {bool ModuleManager::upsert(ManagedModule m){for(auto&x:modules_)if(x.id==m.id){x=std::move(m);return true;}if(m.id.empty()||modules_.size()>=kMax)return false;modules_.push_back(std::move(m));return true;}bool ModuleManager::erase(const std::string&id)noexcept{for(auto it=modules_.begin();it!=modules_.end();++it)if(it->id==id){modules_.erase(it);return true;}return false;}bool ModuleManager::transition(const std::string&id,ModuleState s)noexcept{
 for(auto& x : modules_) {
 if(x.id != id) continue;
 const auto from=x.state;
 const bool allowed=from==s||
  (from==ModuleState::Available&&s==ModuleState::Installed)||
  (from==ModuleState::Installed&&(s==ModuleState::Active||s==ModuleState::Failed))||
  (from==ModuleState::Active&&(s==ModuleState::Suspended||s==ModuleState::Installed||s==ModuleState::Failed))||
  (from==ModuleState::Suspended&&(s==ModuleState::Active||s==ModuleState::Installed||s==ModuleState::Failed))||
  (from==ModuleState::Failed&&x.rollback_available&&s==ModuleState::Installed);
 if(!allowed)return false;
 x.state=s;
 return true;
 }
 return false;
}
bool ModuleManager::mark_rollback(const std::string&id,bool v)noexcept{for(auto&x:modules_)if(x.id==id){x.rollback_available=v;return true;}return false;}}
