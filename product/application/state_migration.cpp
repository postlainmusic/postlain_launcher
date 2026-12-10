#include "product/application/state_migration.hpp"
#include <cstdio>
#include <fstream>
#include <limits>
#include <system_error>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif
namespace {
bool durable_file(const std::string& p) noexcept {
#ifndef _WIN32
 int fd=::open(p.c_str(),O_RDONLY);if(fd<0)return false;const bool ok=::fsync(fd)==0;::close(fd);return ok;
#else
 (void)p;return true;
#endif
}
bool durable_parent(const std::string& p) noexcept {
#ifndef _WIN32
 const auto slash=p.find_last_of('/');const std::string dir=slash==std::string::npos?".":p.substr(0,slash);int fd=::open(dir.c_str(),O_RDONLY|O_DIRECTORY);if(fd<0)return false;const bool ok=::fsync(fd)==0;::close(fd);return ok;
#else
 (void)p;return true;
#endif
}
}
namespace postlain::product {
plf_status StateMigration::begin(MigrationPlan p)noexcept{if(begun_||!p.to_schema||p.to_schema<p.from_schema||!p.generation)return PLF_INVALID_ARGUMENT;plan_=p;begun_=true;validated_=false;staged_.clear();return PLF_OK;}
plf_status StateMigration::stage(std::string s)noexcept{if(!begun_||s.empty())return PLF_INVALID_STATE;try{staged_=std::move(s);}catch(...){return PLF_OUT_OF_MEMORY;}validated_=false;return PLF_OK;}
plf_status StateMigration::validate(bool valid)noexcept{if(!begun_||staged_.empty())return PLF_INVALID_STATE;if(!valid){rollback();return PLF_INVALID_ARGUMENT;}validated_=true;return PLF_OK;}
plf_status StateMigration::commit(std::string& durable,uint32_t& schema)noexcept{if(!begun_||!validated_||schema!=plan_.from_schema)return PLF_INVALID_STATE;try{std::string next=staged_;durable.swap(next);schema=plan_.to_schema;rollback();return PLF_OK;}catch(...){return PLF_OUT_OF_MEMORY;}}
plf_status StateMigration::commit_durable(const std::string& path)noexcept{
 if(!begun_||!validated_||path.empty()||staged_.size()>std::numeric_limits<uint32_t>::max())return PLF_INVALID_STATE;
 const std::string next=path+".next",previous=path+".previous";
 try{
  {std::ofstream out(next,std::ios::binary|std::ios::trunc);if(!out)return PLF_INTERNAL_ERROR;
   const uint32_t magic=0x31534c50u,schema=plan_.to_schema,size=static_cast<uint32_t>(staged_.size());const uint64_t generation=plan_.generation;
   out.write(reinterpret_cast<const char*>(&magic),sizeof(magic));out.write(reinterpret_cast<const char*>(&schema),sizeof(schema));out.write(reinterpret_cast<const char*>(&generation),sizeof(generation));out.write(reinterpret_cast<const char*>(&size),sizeof(size));out.write(staged_.data(),staged_.size());out.flush();if(!out)return PLF_INTERNAL_ERROR;}if(!durable_file(next))return PLF_INTERNAL_ERROR;
  std::remove(previous.c_str());const bool had_previous=std::rename(path.c_str(),previous.c_str())==0;
  if(std::rename(next.c_str(),path.c_str())!=0){if(had_previous)std::rename(previous.c_str(),path.c_str());std::remove(next.c_str());return PLF_INTERNAL_ERROR;}if(!durable_parent(path)){if(had_previous){std::remove(path.c_str());std::rename(previous.c_str(),path.c_str());(void)durable_parent(path);}return PLF_INTERNAL_ERROR;}
  rollback();return PLF_OK;
 }catch(...){std::remove(next.c_str());return PLF_INTERNAL_ERROR;}
}
plf_status StateMigration::load_durable(const std::string& path,std::string& state,uint32_t& schema,uint64_t& generation)noexcept{
 if(path.empty())return PLF_INVALID_ARGUMENT;
 try{std::ifstream in(path,std::ios::binary);if(!in)return PLF_NOT_FOUND;uint32_t magic=0,size=0,next_schema=0;uint64_t next_generation=0;
  in.read(reinterpret_cast<char*>(&magic),sizeof(magic));in.read(reinterpret_cast<char*>(&next_schema),sizeof(next_schema));in.read(reinterpret_cast<char*>(&next_generation),sizeof(next_generation));in.read(reinterpret_cast<char*>(&size),sizeof(size));
  if(!in||magic!=0x31534c50u||!next_schema||!next_generation||size>16u*1024u*1024u)return PLF_INVALID_STATE;
  std::string next(size,'\0');in.read(next.data(),size);if(!in||in.peek()!=std::char_traits<char>::eof())return PLF_INVALID_STATE;
  state.swap(next);schema=next_schema;generation=next_generation;return PLF_OK;
 }catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}catch(...){return PLF_INTERNAL_ERROR;}
}
void StateMigration::rollback()noexcept{plan_={};staged_.clear();begun_=false;validated_=false;}
}
