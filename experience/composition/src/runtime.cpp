#include "experience/composition/src/composition_internal.hpp"
using namespace composition;

namespace {
plf_status create(const pxc_config* config,pxc_runtime** out) noexcept {
  if(!out)return PLF_INVALID_ARGUMENT;
  *out=nullptr;
  if(!config||config->struct_size!=sizeof(*config)||config->reserved||
      !config->experience||config->width<1||config->height<1||
      config->width>8192||config->height>8192||
      config->max_nodes<1||config->max_nodes>PXC_MAX_NODES||
      config->max_motions<1||config->max_motions>PXC_MAX_MOTIONS||
      config->max_voices<1||config->max_voices>PXC_MAX_VOICES||
      config->sample_rate<8000||config->sample_rate>192000)
    return PLF_INVALID_ARGUMENT;
  const auto* ee=ple_get_api(1,1);
  const auto* tech=plt_get_api(1,1);
  if(!ee||ee->struct_size<sizeof(ple_api_v1)||!tech||
     tech->struct_size<sizeof(plt_api_v1))return PLF_INCOMPATIBLE_SERVICE;
  ple_snapshot ee_state{};ee_state.struct_size=sizeof(ee_state);
  const auto e=ee->snapshot(config->experience,&ee_state);
  if(e!=PLF_OK)return e;
  if(ee_state.state==PLE_CREATED||ee_state.state==PLE_STOPPED||
     ee_state.state==PLE_FAULTED)return PLF_INVALID_STATE;
  if(config->technology){
    plt_snapshot ts{};ts.struct_size=sizeof(ts);
    const auto status=tech->snapshot(config->technology,&ts);
    if(status!=PLF_OK)return status;
  }
  const uint64_t pixels=static_cast<uint64_t>(config->width)*config->height*4;
  const uint64_t owned=sizeof(pxc_runtime)+
    static_cast<uint64_t>(config->max_nodes)*sizeof(Node)+
    static_cast<uint64_t>(config->max_motions)*sizeof(Motion)+
    static_cast<uint64_t>(config->max_voices)*sizeof(Voice)+pixels+
    2048ull*2*sizeof(int16_t);
  if(config->memory_budget_bytes<owned)return PLF_OUT_OF_MEMORY;
  pxc_runtime* ptr=new(std::nothrow) pxc_runtime;
  if(!ptr)return PLF_OUT_OF_MEMORY;
  ptr->nodes.reset(new(std::nothrow) Node[config->max_nodes]{});
  ptr->motions.reset(new(std::nothrow) Motion[config->max_motions]{});
  ptr->voices.reset(new(std::nothrow) Voice[config->max_voices]{});
  ptr->pixels.reset(new(std::nothrow) uint8_t[static_cast<size_t>(pixels)]{});
  ptr->audio_scratch.reset(new(std::nothrow) int16_t[2048*2]{});
  if(!ptr->nodes||!ptr->motions||!ptr->voices||!ptr->pixels||!ptr->audio_scratch){
    delete ptr;return PLF_OUT_OF_MEMORY;
  }
  ptr->experience=config->experience;ptr->bridge=config->technology;
  ptr->ee=ee;ptr->tech=tech;ptr->width=config->width;
  ptr->height=config->height;ptr->max_nodes=config->max_nodes;
  ptr->max_motions=config->max_motions;ptr->max_voices=config->max_voices;
  ptr->sample_rate=config->sample_rate;ptr->limit=config->memory_budget_bytes;
  ptr->owned=owned;
  ptr->prefs={sizeof(pxc_preferences),60,PXC_PREFERENCE_BALANCED,0,0,0,1,1};
  *out=ptr;return PLF_OK;
}
plf_status destroy_checked(pxc_runtime** owner) noexcept {
  if(!owner||!*owner)return PLF_INVALID_ARGUMENT;
  auto* ptr=*owner;
  if(ptr->gate.test_and_set(std::memory_order_acquire))return PLF_INVALID_STATE;
  if(ptr->owner!=std::this_thread::get_id()){
    ptr->gate.clear(std::memory_order_release);
    return PLF_INVALID_STATE;
  }
  /* External owners quiesce concurrent callers, the Technology Bridge, and
   * Experience handles themselves. No borrowed handles are freed. */
  delete ptr;*owner=nullptr;return PLF_OK;
}
plf_status node_upsert(pxc_runtime* ptr,pxc_node* node) noexcept {
  return guarded(ptr,[&](Runtime& s){return upsert(s,node);});
}
plf_status node_remove(pxc_runtime* ptr,uint64_t id) noexcept {
  return guarded(ptr,[&](Runtime& s){return remove(s,id);});
}
plf_status node_get(pxc_runtime* ptr,uint64_t id,pxc_node* output) noexcept {
  return guarded(ptr,[&](Runtime& s){return get(s,id,output);});
}
plf_status style(pxc_runtime* ptr,const pxc_style* data) noexcept {
  return guarded(ptr,[&](Runtime& s){return style_set(s,data);});
}
plf_status visual(pxc_runtime* ptr,const pxc_visual_profile* profile) noexcept {
  return guarded(ptr,[&](Runtime& s){return visual_profile_set(s,profile);});
}
plf_status texture(pxc_runtime* ptr,const pxc_texture* data) noexcept {
  return guarded(ptr,[&](Runtime& s){return texture_set(s,data);});
}
plf_status remove_texture(pxc_runtime* ptr,uint64_t id) noexcept {
  return guarded(ptr,[&](Runtime& s){return texture_remove(s,id);});
}
plf_status font(pxc_runtime* ptr,const pxc_bitmap_font* data) noexcept {
  return guarded(ptr,[&](Runtime& s){return font_set(s,data);});
}
plf_status glyphs(pxc_runtime* ptr,const pxc_glyph_atlas* data) noexcept {
  return guarded(ptr,[&](Runtime& s){return glyph_atlas_set(s,data);});
}
plf_status text(pxc_runtime* ptr,uint64_t id,const char* data,size_t length) noexcept {
  return guarded(ptr,[&](Runtime& s){return text_set(s,id,data,length);});
}
plf_status focus(pxc_runtime* ptr,uint64_t id) noexcept {
  return guarded(ptr,[&](Runtime& s){return focus_set(s,id);});
}
plf_status focus_direction(pxc_runtime* ptr,uint32_t direction,uint64_t* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return focus_move(s,direction,out);});
}
plf_status remap(pxc_runtime* ptr,const pxc_remap* entry) noexcept {
  return guarded(ptr,[&](Runtime& s){return remap_set(s,entry);});
}
plf_status route(pxc_runtime* ptr,const pxc_input* value) noexcept {
  return guarded(ptr,[&](Runtime& s){return input(s,value);});
}
plf_status drain(pxc_runtime* ptr,uint32_t maximum,uint32_t* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return input_drain(s,maximum,out);});
}
plf_status poll_action(pxc_runtime* ptr,pxc_action* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return action_poll(s,out);});
}
plf_status animate(pxc_runtime* ptr,pxc_motion* value) noexcept {
  return guarded(ptr,[&](Runtime& s){return motion_start(s,value);});
}
plf_status cancel(pxc_runtime* ptr,uint64_t id) noexcept {
  return guarded(ptr,[&](Runtime& s){return motion_cancel(s,id);});
}
plf_status time(pxc_runtime* ptr,uint64_t ns) noexcept {
  return guarded(ptr,[&](Runtime& s){return tick(s,ns);});
}
plf_status compose(pxc_runtime* ptr,pxc_frame* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return render(s,out);});
}
plf_status display(pxc_runtime* ptr,uint64_t ns) noexcept {
  return guarded(ptr,[&](Runtime& s){return present(s,ns);});
}
plf_status play(pxc_runtime* ptr,pxc_sonic_cue* cue) noexcept {
  return guarded(ptr,[&](Runtime& s){return sonic_play(s,cue);});
}
plf_status mix(pxc_runtime* ptr,int16_t* out,uint32_t count,uint64_t ns) noexcept {
  return guarded(ptr,[&](Runtime& s){return sonic_mix(s,out,count,ns);});
}
plf_status submit(pxc_runtime* ptr,uint32_t count,uint64_t ns) noexcept {
  return guarded(ptr,[&](Runtime& s){return sonic_submit(s,count,ns);});
}
plf_status haptic(pxc_runtime* ptr,const pxc_haptic_cue* cue) noexcept {
  return guarded(ptr,[&](Runtime& s){return haptic_schedule(s,cue);});
}
plf_status haptic_output(pxc_runtime* ptr,uint64_t ns,pxc_haptic_output cb,void* user) noexcept {
  return guarded(ptr,[&](Runtime& s){return haptic_flush(s,ns,cb,user);});
}
plf_status preferences(pxc_runtime* ptr,const pxc_preferences* prefs) noexcept {
  return guarded(ptr,[&](Runtime& s){return preferences_set(s,prefs);});
}
plf_status telemetry(pxc_runtime* ptr,const pxc_telemetry* sample) noexcept {
  return guarded(ptr,[&](Runtime& s){return telemetry_feed(s,sample);});
}
plf_status component(pxc_runtime* ptr,const pxc_component* desc,uint64_t* id) noexcept {
  return guarded(ptr,[&](Runtime& s){return component_create(s,desc,id);});
}
plf_status accessibility(pxc_runtime* ptr,uint64_t id,pxc_accessibility* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return accessibility_get(s,id,out);});
}
plf_status mode(pxc_runtime* ptr,uint32_t desired) noexcept {
  return guarded(ptr,[&](Runtime& s){return render_mode_set(s,desired);});
}
plf_status report(pxc_runtime* ptr,pxc_qualification* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return qualification(s,out);});
}
plf_status recovery(pxc_runtime* ptr,uint32_t begin,uint64_t now) noexcept {
  return guarded(ptr,[&](Runtime& s){return recovery_checkpoint(s,begin,now);});
}
plf_status evaluate(pxc_runtime* ptr,const pxc_qualification_requirements* req,
                   pxc_qualification_verdict* out) noexcept {
  return guarded(ptr,[&](Runtime& s){return qualification_evaluate(s,req,out);});
}
const pxc_api_v1 api{
  sizeof(pxc_api_v1),PXC_ABI_MAJOR,PXC_ABI_MINOR,
  create,destroy_checked,node_upsert,node_remove,node_get,style,visual,texture,
  remove_texture,font,text,focus,focus_direction,remap,route,drain,poll_action,animate,
  cancel,time,compose,display,play,mix,submit,haptic,haptic_output,
  preferences,telemetry,component,accessibility,report,recovery,evaluate,mode,glyphs
};
} // namespace
extern "C" const pxc_api_v1* pxc_get_api(uint32_t major,uint32_t minimum_minor) {
  return major==PXC_ABI_MAJOR && minimum_minor<=PXC_ABI_MINOR?&api:nullptr;
}
