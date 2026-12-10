#include "product/application/state_migration.hpp"
namespace postlain::product {
plf_status StateMigration::begin(MigrationPlan p)noexcept{if(begun_||!p.to_schema||p.to_schema<p.from_schema||!p.generation)return PLF_INVALID_ARGUMENT;plan_=p;begun_=true;validated_=false;staged_.clear();return PLF_OK;}
plf_status StateMigration::stage(std::string s)noexcept{if(!begun_||s.empty())return PLF_INVALID_STATE;try{staged_=std::move(s);}catch(...){return PLF_OUT_OF_MEMORY;}validated_=false;return PLF_OK;}
plf_status StateMigration::validate(bool valid)noexcept{if(!begun_||staged_.empty())return PLF_INVALID_STATE;if(!valid){rollback();return PLF_INVALID_ARGUMENT;}validated_=true;return PLF_OK;}
plf_status StateMigration::commit(std::string& durable,uint32_t& schema)noexcept{if(!begun_||!validated_||schema!=plan_.from_schema)return PLF_INVALID_STATE;try{std::string next=staged_;durable.swap(next);schema=plan_.to_schema;rollback();return PLF_OK;}catch(...){return PLF_OUT_OF_MEMORY;}}
void StateMigration::rollback()noexcept{plan_={};staged_.clear();begun_=false;validated_=false;}
}
