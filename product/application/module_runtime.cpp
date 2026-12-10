#include "product/application/module_runtime.hpp"
#include "product/application/distribution_runtime.hpp"
#include <utility>
namespace postlain::product {
static plf_string_view sv(const std::string&s){return{s.data(),s.size()};}
static plf_status downloaded_noop(void*,plf_context*)noexcept{return PLF_OK;}
ModuleRuntime::~ModuleRuntime()noexcept{(void)shutdown();}
plf_status ModuleRuntime::initialize(ApplicationContext&app,ModuleManager&m,pfm_registry* existing)noexcept{
 if(registry_)return PLF_INVALID_STATE;
 api_=pfm_get_api(PFM_ABI_MAJOR,PFM_ABI_MINOR);
 if(!api_)return PLF_INCOMPATIBLE_SERVICE;
 if(existing){registry_=existing;owns_registry_=false;}else{auto s=api_->create(app.borrowed_application(),&registry_);if(s!=PLF_OK){api_=nullptr;return s;}owns_registry_=true;}
 manager_=&m;return PLF_OK;
}
plf_status ModuleRuntime::register_downloaded(const ArtifactSpec&s)noexcept{
 if(!api_||!registry_||!manager_||s.kind!=ArtifactKind::Executable||s.id.empty()||!s.version)return PLF_INVALID_ARGUMENT;
 if((s.capabilities&~host_capabilities_)!=0)return PLF_INCOMPATIBLE_SERVICE;
 if(s.minimum_state_schema>s.state_schema||s.dependencies.size()>64||s.budget.cpu_permille>1000||s.budget.gpu_permille>1000||s.budget.background_permille>1000)return PLF_INVALID_ARGUMENT;
 for(const auto& current:manager_->modules())if(current.id==s.id&&current.state_schema&&s.minimum_state_schema>current.state_schema)return PLF_INCOMPATIBLE_SERVICE;
 std::vector<plm_dependency> dependencies;try{dependencies.reserve(s.dependencies.size());}catch(...){return PLF_OUT_OF_MEMORY;}
 for(const auto& d:s.dependencies){
  if(d.id.empty()||!d.minimum_version)return PLF_INVALID_ARGUMENT;
  bool found=false;for(const auto& m:manager_->modules())if(m.id==d.id&&m.version>=d.minimum_version){found=true;break;}
  if(!found&&!d.optional)return PLF_INCOMPATIBLE_SERVICE;
  plm_dependency dep{};dep.module_id=sv(d.id);dep.minimum.major=static_cast<uint32_t>(d.minimum_version>>32);dep.minimum.minor=static_cast<uint32_t>(d.minimum_version&0xffffffffu);dep.optional=d.optional?1u:0u;dependencies.push_back(dep);
 }
 pfm_manifest manifest{};manifest.struct_size=sizeof(manifest);manifest.kind=PFM_EXTENSION;
 manifest.descriptor.struct_size=sizeof(manifest.descriptor);manifest.descriptor.module_id=sv(s.id);
 manifest.descriptor.module_version.major=static_cast<uint32_t>(s.version>>32);
 manifest.descriptor.module_version.minor=static_cast<uint32_t>(s.version&0xffffffffu);
 manifest.descriptor.contract_major=PLM_CONTRACT_MAJOR;manifest.descriptor.contract_minor=PLM_CONTRACT_MINOR;manifest.descriptor.required_capabilities=s.capabilities;manifest.descriptor.dependencies=dependencies.data();manifest.descriptor.dependency_count=dependencies.size();
 manifest.descriptor.initialize=downloaded_noop;manifest.descriptor.start=downloaded_noop;manifest.descriptor.stop=downloaded_noop;manifest.descriptor.shutdown=downloaded_noop;
 manifest.descriptor.suspend=downloaded_noop;manifest.descriptor.resume=downloaded_noop;
 auto st=api_->register_module(registry_,&manifest);if(st!=PLF_OK)return st;
 ManagedModule managed{};managed.id=s.id;managed.version=s.version;managed.state=ModuleState::Installed;managed.required_capabilities=s.capabilities;managed.optional_capabilities=s.optional_capabilities;managed.budget=s.budget;managed.generation=s.generation?s.generation:s.version;managed.state_schema=s.state_schema;managed.minimum_state_schema=s.minimum_state_schema;
 if(!manager_->upsert(std::move(managed))){(void)api_->unregister_module(registry_,sv(s.id));return PLF_QUEUE_FULL;}
 return PLF_OK;
}
plf_status ModuleRuntime::unregister_downloaded(const std::string&id)noexcept{if(!api_||!registry_||!manager_||id.empty())return PLF_INVALID_ARGUMENT;auto st=api_->unregister_module(registry_,sv(id));if(st!=PLF_OK)return st;return manager_->erase(id)?PLF_OK:PLF_INVALID_STATE;}
plf_status ModuleRuntime::activate(const std::string&id)noexcept{if(!api_||!registry_||!manager_)return PLF_INVALID_STATE;if(!manager_->compatible(id,host_capabilities_))return PLF_INCOMPATIBLE_SERVICE;auto s=api_->activate(registry_,sv(id));const auto state=s==PLF_OK?ModuleState::Active:ModuleState::Failed;if(!manager_->transition(id,state)){if(s==PLF_OK)return PLF_INVALID_STATE;return s;}return s;}
plf_status ModuleRuntime::suspend(const std::string&id)noexcept{if(!api_||!registry_||!manager_)return PLF_INVALID_STATE;auto s=api_->suspend(registry_,sv(id));if(s==PLF_OK&&!manager_->transition(id,ModuleState::Suspended))return PLF_INVALID_STATE;return s;}
plf_status ModuleRuntime::resume(const std::string&id)noexcept{if(!api_||!registry_||!manager_)return PLF_INVALID_STATE;auto s=api_->resume(registry_,sv(id));if(s==PLF_OK&&!manager_->transition(id,ModuleState::Active))return PLF_INVALID_STATE;return s;}
plf_status ModuleRuntime::stop(const std::string&id,uint32_t timeout)noexcept{if(!api_||!registry_||!manager_)return PLF_INVALID_STATE;auto s=api_->stop(registry_,sv(id),timeout);if(s==PLF_OK&&!manager_->transition(id,ModuleState::Installed))return PLF_INVALID_STATE;return s;}
plf_status ModuleRuntime::confirm_healthy(const std::string&id)noexcept{if(!manager_||id.empty())return PLF_INVALID_ARGUMENT;return manager_->commit_generation(id)?PLF_OK:PLF_INVALID_STATE;}
plf_status ModuleRuntime::mark_rollback_available(const std::string&id,bool value)noexcept{if(!manager_||id.empty())return PLF_INVALID_ARGUMENT;return manager_->mark_rollback(id,value)?PLF_OK:PLF_NOT_FOUND;}
plf_status ModuleRuntime::record_boot_failure(const std::string&id)noexcept{if(!manager_||id.empty())return PLF_INVALID_ARGUMENT;return manager_->record_boot_failure(id)?PLF_OK:PLF_NOT_FOUND;}
plf_status ModuleRuntime::restore_last_known_good(const std::string&id)noexcept{
 if(!api_||!registry_||!manager_||id.empty())return PLF_INVALID_ARGUMENT;
 auto stop_status=api_->stop(registry_,sv(id),50);
 if(stop_status!=PLF_OK&&stop_status!=PLF_INVALID_STATE)return stop_status;
 return manager_->restore_last_known_good(id)?PLF_OK:PLF_INVALID_STATE;
}
plf_status ModuleRuntime::shutdown()noexcept{
 if(!registry_){api_=nullptr;manager_=nullptr;owns_registry_=false;return PLF_OK;}if(!api_)return PLF_INVALID_STATE;
 pfm_snapshot snap{};snap.struct_size=sizeof(snap);auto s=api_->snapshot(registry_,&snap);if(s!=PLF_OK)return s;
 if(manager_&&!manager_->modules().empty())return PLF_INVALID_STATE;
 if(owns_registry_){if(snap.registered_modules)return PLF_INVALID_STATE;s=api_->destroy_checked(&registry_);if(s!=PLF_OK)return s;}
 registry_=nullptr;api_=nullptr;manager_=nullptr;owns_registry_=false;return PLF_OK;
}
}
