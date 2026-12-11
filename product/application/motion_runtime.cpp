#include "product/application/motion_runtime.hpp"
#include <algorithm>
namespace postlain::product {
plf_status MotionRuntime::define(MotionTrack t){if(t.id.empty()||t.keys.empty())return PLF_INVALID_ARGUMENT;uint32_t last=0;for(size_t i=0;i<t.keys.size();++i){if(i&&t.keys[i].at_ms<=last)return PLF_INVALID_ARGUMENT;last=t.keys[i].at_ms;}for(auto&x:tracks_)if(x.id==t.id){x=std::move(t);return PLF_OK;}tracks_.push_back(std::move(t));return PLF_OK;}
float MotionRuntime::sample(std::string_view id,uint32_t ms,bool reduced)const noexcept{for(const auto&t:tracks_)if(t.id==id){if(reduced)return t.keys.back().value;uint32_t d=t.keys.back().at_ms;if(t.loop&&d)ms%=d;if(ms<=t.keys.front().at_ms)return t.keys.front().value;for(size_t i=1;i<t.keys.size();++i)if(ms<=t.keys[i].at_ms){const auto&a=t.keys[i-1];const auto&b=t.keys[i];float x=float(ms-a.at_ms)/float(b.at_ms-a.at_ms);if(t.curve==MotionCurve::EaseIn)x*=x;else if(t.curve==MotionCurve::EaseOut)x=1-(1-x)*(1-x);else if(t.curve==MotionCurve::EaseInOut)x=x*x*(3-2*x);return a.value+(b.value-a.value)*x;}return t.keys.back().value;}return 0.f;}
}
