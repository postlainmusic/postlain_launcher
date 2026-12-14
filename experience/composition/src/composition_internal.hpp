#pragma once
#include "experience/composition/abi/postlain_composition.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <thread>
#include <utility>

namespace composition {
struct Rect {float x=0,y=0,w=0,h=0;};
struct Node {
  bool live=false,effective_visible=false;
  uint32_t generation=1;
  pxc_node desc{};
  char text[128]{};
  Rect world{},clip{};
  float effective_opacity=1;
  uint32_t depth=0;
};
struct Texture {
  uint64_t id=0;
  uint32_t width=0,height=0,stride=0;
  std::unique_ptr<uint8_t[]> pixels;
  uint64_t bytes=0;
  bool opaque=false;
};
struct Motion {
  bool live=false;
  uint64_t id=0;
  pxc_motion config{};
  float initial=0,velocity=0;
  uint64_t last_ns=0,active_start=0;
  bool begun=false;
};
struct Voice {
  bool live=false;
  uint64_t id=0;
  pxc_sonic_cue config{};
  double phase=0;
};
struct Action {pxc_action event{};};
struct Haptic {
  bool live=false;
  pxc_haptic_cue desc{};
};
struct FrameData {
  uint64_t serial=0,scene_revision=0;
  uint32_t items=0,batches=0;
  bool composed=false;
  uint64_t cached_revision=UINT64_MAX;
  uint32_t cached_quality=UINT32_MAX, cached_backend=UINT32_MAX;
};
struct Runtime {
  std::atomic_flag gate=ATOMIC_FLAG_INIT;
  const std::thread::id owner=std::this_thread::get_id();
  ple_engine* experience=nullptr;
  plt_bridge* bridge=nullptr;
  const ple_api_v1* ee=nullptr;
  const plt_api_v1* tech=nullptr;
  uint32_t width=0,height=0,max_nodes=0,max_motions=0,max_voices=0,sample_rate=0;
  uint64_t limit=0,owned=0,scene_revision=0,layout_revision=UINT64_MAX;
  std::unique_ptr<Node[]> nodes;
  std::unique_ptr<Motion[]> motions;
  std::unique_ptr<Voice[]> voices;
  std::array<pxc_style,PXC_MAX_STYLES> styles{};
  std::array<bool,PXC_MAX_STYLES> style_used{};
  std::array<Texture,PXC_MAX_TEXTURES> textures{};
  std::array<Haptic,PXC_MAX_HAPTICS> haptics{};
  std::array<uint32_t,512> order{};
  std::array<uint32_t,512> remap_from{},remap_to{};
  uint32_t remap_count=0;
  std::array<Action,64> actions{};
  uint32_t action_head=0,action_count=0;
  uint64_t action_drops=0;
  uint64_t next_motion=0,next_voice=0,focus=0;
  std::unique_ptr<uint8_t[]> pixels;
  std::unique_ptr<int16_t[]> audio_scratch;
  std::unique_ptr<uint8_t[]> font;
  uint64_t font_bytes=0;
  pxc_bitmap_font font_info{};
  std::unique_ptr<uint8_t[]> fallback_font;
  std::unique_ptr<uint32_t[]> fallback_codepoints;
  uint64_t fallback_font_bytes=0;
  pxc_glyph_atlas fallback_info{};
  FrameData frame{};
  uint64_t frames_drawn=0,frames_submitted=0,frames_failed=0;
  uint64_t last_present_ns=0,frames_throttled=0;
  uint32_t render_pass_count=0,motion_cursor=0;
  uint32_t render_mode=PXC_RENDER_CPU,render_backend=PXC_RENDER_CPU;
  uint32_t gpu_instance_count=0;
  std::array<plt_scene_instance,PXC_MAX_NODES> gpu_instances{};
  uint64_t gpu_scene_frames=0,cpu_raster_frames=0,reused_frames=0;
  bool recovery_active=false;
  uint64_t recovery_start_ns=0,recovery_faults_before=0,recovery_surface_before=0;
  uint64_t recovery_completed=0,recovery_failed=0,last_recovery_ns=0;
  uint64_t inputs=0,audio_mixed=0,haptics_emitted=0;
  uint64_t audio_clock_ns=0,audio_clock_frames=0,audio_observed_queued=0;
  pxc_preferences prefs{};
  pxc_visual_profile visual{sizeof(pxc_visual_profile),0x000000ffu,{0,0},0.f,1.f,1.f,0.f,0.f};
  uint32_t quality=3,thermal_pressure=0,energy_pressure=0;
  uint32_t degrade_streak=0,recover_streak=0;
  uint64_t smoothed_frame_ns=0,previous_frame_ns=0,smoothed_gpu_ns=0;
  std::array<uint64_t,PXC_MAX_FRAME_SAMPLES> frame_samples{},gpu_samples{};
  uint32_t sample_count=0,sample_cursor=0,gpu_count=0;
  uint64_t frames_over_budget=0,now_ns=0,last_input_time=0,last_telemetry_time=0;
  std::array<uint64_t,PXC_MAX_FRAME_SAMPLES> cpu_samples{};
};
inline bool finite(float f){return std::isfinite(f);}
inline float clamp(float v,float lo,float hi){return std::clamp(v,lo,hi);}
inline uint64_t handle(uint32_t index,uint32_t generation){
  return (static_cast<uint64_t>(generation)<<32)|(static_cast<uint64_t>(index)+1);
}
inline Node* lookup(Runtime& r,uint64_t id){
  const uint32_t raw=static_cast<uint32_t>(id);
  if(!raw || raw>r.max_nodes)return nullptr;
  auto& n=r.nodes[raw-1];
  if(!n.live || n.generation!=static_cast<uint32_t>(id>>32))return nullptr;
  return &n;
}
inline const Node* lookup(const Runtime& r,uint64_t id){
  const uint32_t raw=static_cast<uint32_t>(id);
  if(!raw || raw>r.max_nodes)return nullptr;
  const auto& n=r.nodes[raw-1];
  return n.live && n.generation==static_cast<uint32_t>(id>>32)?&n:nullptr;
}
inline bool is_visible(const Node& n){
  return (n.desc.flags&PXC_VISIBLE)!=0 && !(n.desc.flags&PXC_DISABLED);
}
inline uint32_t rgba(uint32_t c,unsigned shift){return (c>>shift)&0xffu;}
inline uint32_t pack(uint32_t r,uint32_t g,uint32_t b,uint32_t a){
  return (r<<24)|(g<<16)|(b<<8)|a;
}
inline Rect intersect(Rect a,Rect b){
  const float x=std::max(a.x,b.x),y=std::max(a.y,b.y);
  const float xe=std::min(a.x+a.w,b.x+b.w),ye=std::min(a.y+a.h,b.y+b.h);
  return {x,y,std::max(0.f,xe-x),std::max(0.f,ye-y)};
}
inline bool inside(Rect a,float x,float y){
  return x>=a.x && y>=a.y && x<a.x+a.w && y<a.y+a.h;
}
inline bool valid_node(const pxc_node& n){
  return n.struct_size==sizeof(pxc_node) && !n.reserved &&
    n.kind>=PXC_NODE_LAYER && n.kind<=PXC_NODE_BUTTON &&
    (n.flags&~31u)==0 && finite(n.x)&&finite(n.y)&&finite(n.width)&&
    finite(n.height)&&finite(n.z)&&finite(n.opacity)&&finite(n.corner_radius)&&
    finite(n.scale)&&n.width>=0&&n.width<=8192&&
    n.height>=0&&n.height<=8192&&std::fabs(n.x)<=16384&&
    std::fabs(n.y)<=16384&&std::fabs(n.z)<=100000&&
    n.opacity>=0&&n.opacity<=1&&
    n.scale>=0.05f&&n.scale<=16.f&&n.corner_radius>=0&&
    n.accessible_name[95]=='\0';
}
template<class Fn> plf_status guarded(pxc_runtime* ptr,Fn&& fn) noexcept;
plf_status upsert(Runtime&,pxc_node*);
plf_status remove(Runtime&,uint64_t);
plf_status get(Runtime&,uint64_t,pxc_node*);
plf_status style_set(Runtime&,const pxc_style*);
plf_status visual_profile_set(Runtime&,const pxc_visual_profile*);
void visual_transform(const Runtime&,uint32_t,uint32_t,float&,float&,float&);
plf_status texture_set(Runtime&,const pxc_texture*);
plf_status texture_remove(Runtime&,uint64_t);
plf_status font_set(Runtime&,const pxc_bitmap_font*);
plf_status glyph_atlas_set(Runtime&,const pxc_glyph_atlas*);
plf_status text_set(Runtime&,uint64_t,const char*,size_t);
plf_status layout(Runtime&);
plf_status render(Runtime&,pxc_frame*);
plf_status prepare_gpu_scene(Runtime&,uint32_t item_count);
plf_status present(Runtime&,uint64_t);
plf_status focus_set(Runtime&,uint64_t);
plf_status focus_move(Runtime&,uint32_t,uint64_t*);
plf_status remap_set(Runtime&,const pxc_remap*);
plf_status input(Runtime&,const pxc_input*);
plf_status input_drain(Runtime&,uint32_t,uint32_t*);
plf_status action_poll(Runtime&,pxc_action*);
plf_status motion_start(Runtime&,pxc_motion*);
plf_status motion_cancel(Runtime&,uint64_t);
plf_status tick(Runtime&,uint64_t);
plf_status sonic_play(Runtime&,pxc_sonic_cue*);
plf_status sonic_mix(Runtime&,int16_t*,uint32_t,uint64_t);
plf_status sonic_submit(Runtime&,uint32_t,uint64_t);
plf_status haptic_schedule(Runtime&,const pxc_haptic_cue*);
plf_status haptic_flush(Runtime&,uint64_t,pxc_haptic_output,void*);
plf_status preferences_set(Runtime&,const pxc_preferences*);
plf_status render_mode_set(Runtime&,uint32_t);
plf_status telemetry_feed(Runtime&,const pxc_telemetry*);
plf_status component_create(Runtime&,const pxc_component*,uint64_t*);
plf_status accessibility_get(Runtime&,uint64_t,pxc_accessibility*);
plf_status qualification(Runtime&,pxc_qualification*);
plf_status recovery_checkpoint(Runtime&,uint32_t,uint64_t);
plf_status qualification_evaluate(Runtime&,const pxc_qualification_requirements*,pxc_qualification_verdict*);
} // namespace composition
struct pxc_runtime:composition::Runtime {};
namespace composition {
template<class Fn> plf_status guarded(pxc_runtime* ptr,Fn&& fn) noexcept {
  if(!ptr)return PLF_INVALID_ARGUMENT;
  if(ptr->gate.test_and_set(std::memory_order_acquire))return PLF_INVALID_STATE;
  struct Release{pxc_runtime* p;~Release(){p->gate.clear(std::memory_order_release);}} release{ptr};
  if(ptr->owner!=std::this_thread::get_id())return PLF_INVALID_STATE;
  try{return fn(static_cast<Runtime&>(*ptr));}
  catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
  catch(...){return PLF_INTERNAL_ERROR;}
}
} // namespace composition
