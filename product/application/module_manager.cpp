#include "product/application/module_manager.hpp"
namespace postlain::product {
bool ModuleManager::upsert(ManagedModule m){
 if(m.id.empty())return false;
 for(auto&x:modules_)if(x.id==m.id){
  if(m.generation<x.generation)return false;
  m.previous_generation=x.generation;
  m.last_known_good_generation=x.last_known_good_generation;
  x=std::move(m);return true;
 }
 if(modules_.size()>=kMax)return false;
 modules_.push_back(std::move(m));
 return true;
}
bool ModuleManager::erase(const std::string&id)noexcept{for(auto it=modules_.begin();it!=modules_.end();++it)if(it->id==id){modules_.erase(it);return true;}return false;}
bool ModuleManager::transition(const std::string&id,ModuleState s)noexcept{
 for(auto&x:modules_){if(x.id!=id)continue;const auto from=x.state;
 const bool allowed=from==s||
  (from==ModuleState::Available&&s==ModuleState::Installed)||
  (from==ModuleState::Installed&&(s==ModuleState::Active||s==ModuleState::Failed||s==ModuleState::Quarantined))||
  (from==ModuleState::Active&&(s==ModuleState::Suspended||s==ModuleState::Installed||s==ModuleState::Failed||s==ModuleState::Quarantined))||
  (from==ModuleState::Suspended&&(s==ModuleState::Active||s==ModuleState::Installed||s==ModuleState::Failed||s==ModuleState::Quarantined))||
  (from==ModuleState::Failed&&x.rollback_available&&s==ModuleState::Installed)||
  (from==ModuleState::Quarantined&&x.rollback_available&&s==ModuleState::Installed);
 if(!allowed)return false;
 x.state=s;
 return true;
 }
 return false;
}
bool ModuleManager::mark_rollback(const std::string&id,bool v)noexcept{for(auto&x:modules_)if(x.id==id){x.rollback_available=v;return true;}return false;}
bool ModuleManager::compatible(const std::string&id,uint64_t host)const noexcept{for(const auto&x:modules_)if(x.id==id)return (x.required_capabilities&~host)==0;return false;}
bool ModuleManager::record_boot_failure(const std::string&id)noexcept{for(auto&x:modules_)if(x.id==id){if(x.crash_count<UINT32_MAX)++x.crash_count;if(x.crash_count>=kCrashLoopThreshold)x.state=ModuleState::Quarantined;return true;}return false;}
bool ModuleManager::mark_healthy(const std::string&id)noexcept{for(auto&x:modules_)if(x.id==id){x.crash_count=0;return true;}return false;}
bool ModuleManager::commit_generation(const std::string&id)noexcept{for(auto&x:modules_)if(x.id==id){if(x.state!=ModuleState::Active)return false;x.last_known_good_generation=x.generation;x.previous_generation=0;x.rollback_available=false;x.crash_count=0;return true;}return false;}
bool ModuleManager::restore_last_known_good(const std::string&id)noexcept{for(auto&x:modules_)if(x.id==id){if(!x.rollback_available||!x.last_known_good_generation)return false;x.generation=x.last_known_good_generation;x.previous_generation=0;x.state=ModuleState::Installed;x.rollback_available=false;x.crash_count=0;return true;}return false;}
}
