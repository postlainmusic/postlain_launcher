#include "product/application/media_runtime.hpp"
namespace postlain::product {
plf_status MediaRuntime::open(MediaSource s,uint64_t d,uint64_t&out){if(s.module.empty()||s.uri.empty())return PLF_INVALID_ARGUMENT;MediaSession m{next_++,std::move(s),MediaState::Ready,0,d};out=m.id;sessions_.push_back(std::move(m));return PLF_OK;}
plf_status MediaRuntime::play(uint64_t id)noexcept{for(auto&m:sessions_)if(m.id==id){if(m.state!=MediaState::Ready&&m.state!=MediaState::Paused)return PLF_INVALID_STATE;m.state=MediaState::Playing;return PLF_OK;}return PLF_NOT_FOUND;}
plf_status MediaRuntime::pause(uint64_t id)noexcept{for(auto&m:sessions_)if(m.id==id){if(m.state!=MediaState::Playing)return PLF_INVALID_STATE;m.state=MediaState::Paused;return PLF_OK;}return PLF_NOT_FOUND;}
plf_status MediaRuntime::seek(uint64_t id,uint64_t p)noexcept{for(auto&m:sessions_)if(m.id==id){if(m.duration_ms&&p>m.duration_ms)return PLF_INVALID_ARGUMENT;m.position_ms=p;return PLF_OK;}return PLF_NOT_FOUND;}
plf_status MediaRuntime::close(uint64_t id)noexcept{for(auto i=sessions_.begin();i!=sessions_.end();++i)if(i->id==id){sessions_.erase(i);return PLF_OK;}return PLF_NOT_FOUND;}
const MediaSession* MediaRuntime::session(uint64_t id)const noexcept{for(const auto&m:sessions_)if(m.id==id)return &m;return nullptr;}
}
