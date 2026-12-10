#include "experience/composition/abi/postlain_composition.h"
#include "platform/adapters/host/postlain_host_adapter.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"COMPOSITION FAIL %s:%d %s\n",__FILE__,__LINE__,#x);abort();} }while(0)
int main(void){
  const pxc_api_v1* api=pxc_get_api(1,PXC_ABI_MINOR);
  const plt_api_v1* bridge_api=plt_get_api(1,3);
  const ple_api_v1* kernel=ple_get_api(1,1);
  const plp_api_v1* platform=plp_get_api(1,0);
  CHECK(api && bridge_api && kernel && platform);
  CHECK(api==pxc_get_api(1,0) && api->minor==PXC_ABI_MINOR && api->glyph_atlas_set);
  CHECK(!pxc_get_api(1,PXC_ABI_MINOR+1) && !plt_get_api(1,4));
  CHECK(api->render_mode_set && bridge_api->scene_supported &&
        bridge_api->present_scene && bridge_api->gpu_timing);
  plp_adapter_v1 adapter={0};adapter.struct_size=sizeof(adapter);
  CHECK(plp_host_adapter_make(&adapter)==PLF_OK);
  plp_host* host=NULL;
  CHECK(platform->create(&adapter,&host)==PLF_OK);
  ple_create_options opts={0};
  opts.struct_size=sizeof(opts);opts.platform_host=host;
  opts.event_capacity=64;opts.memory_budget_bytes=65536;
  opts.frame_budget_ns=16666666;
  ple_engine* ee=NULL;
  CHECK(kernel->create(&opts,&ee)==PLF_OK);
  CHECK(kernel->prepare(ee)==PLF_OK);
  ple_surface surface={0};surface.struct_size=sizeof(surface);
  surface.native_surface=(void*)(uintptr_t)1;
  surface.width=64;surface.height=64;surface.generation=1;
  CHECK(kernel->attach_surface(ee,&surface)==PLF_OK);
  CHECK(kernel->activate(ee)==PLF_OK);
  plt_config bridge_opts={0};bridge_opts.struct_size=sizeof(bridge_opts);
  bridge_opts.experience=ee;
  plt_bridge* bridge=NULL;
  CHECK(bridge_api->create(&bridge_opts,&bridge)==PLF_OK);
  uint32_t gpu=99;
  CHECK(bridge_api->scene_supported(bridge,&gpu)==PLF_OK && gpu==0);
  plt_gpu_timing timing={0};timing.struct_size=sizeof(timing);
  CHECK(bridge_api->gpu_timing(bridge,&timing)==PLF_OK && !timing.supported);
  pxc_config cfg={0};cfg.struct_size=sizeof(cfg);
  cfg.width=64;cfg.height=64;cfg.max_nodes=32;
  cfg.max_motions=8;cfg.max_voices=4;cfg.sample_rate=48000;
  cfg.memory_budget_bytes=4*1024*1024;
  cfg.experience=ee;cfg.technology=bridge;
  pxc_runtime* ctx=NULL;
  CHECK(api->create(&cfg,&ctx)==PLF_OK && ctx);
  pxc_node root={0};root.struct_size=sizeof(root);
  root.kind=PXC_NODE_LAYER;root.flags=PXC_VISIBLE;
  root.width=64;root.height=64;root.opacity=1;root.scale=1;
  CHECK(api->node_upsert(ctx,&root)==PLF_OK);
  pxc_node child={0};child.struct_size=sizeof(child);
  child.kind=PXC_NODE_PANEL;
  child.flags=PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE;
  child.parent=root.id;child.width=32;child.height=32;
  child.x=2;child.y=3;child.scale=1;child.opacity=1;
  child.rgba=0x3366ccffu;
  CHECK(api->node_upsert(ctx,&child)==PLF_OK);
  CHECK(api->render_mode_set(ctx,PXC_RENDER_GPU_REQUIRED)==PLF_OK);
  pxc_frame frame={0};frame.struct_size=sizeof(frame);
  CHECK(api->render(ctx,&frame)==PLF_NOT_FOUND);
  CHECK(api->render_mode_set(ctx,PXC_RENDER_GPU_AUTO)==PLF_OK);
  CHECK(api->render(ctx,&frame)==PLF_OK && frame.rgba8);
  CHECK(frame.width==64 && frame.draw_items==1);
  const unsigned char* pixel=frame.rgba8+(10*64+10)*4;
  CHECK(pixel[0]>30 && pixel[2]>150);
  const uint64_t serial=frame.frame_serial;
  CHECK(api->render(ctx,&frame)==PLF_OK && frame.frame_serial>serial);
  pxc_qualification q={0};q.struct_size=sizeof(q);
  CHECK(api->qualification(ctx,&q)==PLF_OK);
  CHECK(q.cpu_raster_frames>=1 && q.reused_frames>=1);
  CHECK(q.gpu_scene_frames==0 && q.current_render_backend==PXC_RENDER_CPU);
  /* Updating buttons must not erase their text and UTF-8 bytes must not
   * be misinterpreted as independent glyphs in the CPU atlas path. */
  pxc_node button={0};button.struct_size=sizeof(button);
  button.kind=PXC_NODE_BUTTON;button.flags=PXC_VISIBLE;
  button.parent=root.id;button.width=25;button.height=14;
  button.x=1;button.y=38;button.opacity=1;button.scale=1;
  button.rgba=0x55aaccffu;
  CHECK(api->node_upsert(ctx,&button)==PLF_OK);
  const char* caption="UTF-8 \xc3\xa9";
  CHECK(api->text_set(ctx,button.id,caption,8)==PLF_OK);
  /* Sparse Unicode coverage accepts Vietnamese scalars without allocating the
   * whole U+0080..U+01B0 range. Invalid UTF-8 is rejected at the ABI edge. */
  uint32_t vietnamese[3]={0x0111u,0x01a1u,0x01b0u};
  uint8_t sparse_pixels[3*4]={255,0,0,255,0,255,255,0,255,255,0,255};
  pxc_glyph_atlas sparse={0};sparse.struct_size=sizeof(sparse);
  sparse.glyph_width=2;sparse.glyph_height=2;sparse.columns=3;sparse.glyph_count=3;
  sparse.stride_bytes=6;sparse.codepoints=vietnamese;sparse.alpha8=sparse_pixels;
  CHECK(api->glyph_atlas_set(ctx,&sparse)==PLF_OK);
  const char vietnamese_text[]={ (char)0xc4,(char)0x91,(char)0xc6,(char)0xa1,(char)0xc6,(char)0xb0 };
  CHECK(api->text_set(ctx,button.id,vietnamese_text,sizeof(vietnamese_text))==PLF_OK);
  const char invalid_utf8[]={ (char)0xc0,(char)0xaf };
  CHECK(api->text_set(ctx,button.id,invalid_utf8,sizeof(invalid_utf8))==PLF_INVALID_ARGUMENT);
  button.x=2;
  CHECK(api->node_upsert(ctx,&button)==PLF_OK);
  CHECK(api->render_mode_set(ctx,PXC_RENDER_GPU_REQUIRED)==PLF_OK);
  CHECK(api->render(ctx,&frame)==PLF_NOT_FOUND);
  CHECK(api->render_mode_set(ctx,PXC_RENDER_CPU)==PLF_OK);
  CHECK(api->render(ctx,&frame)==PLF_OK);
  child.x=7;
  CHECK(api->node_upsert(ctx,&child)==PLF_OK);
  CHECK(api->render(ctx,&frame)==PLF_OK && frame.rgba8);
  pxc_preferences preferences={0};preferences.struct_size=sizeof(preferences);
  preferences.target_fps=60;preferences.sound_enabled=1;
  preferences.haptic_enabled=1;
  CHECK(api->preferences_set(ctx,&preferences)==PLF_OK);
  CHECK(api->timeline_tick(ctx,100)==PLF_OK);
  pxc_sonic_cue sound={0};sound.struct_size=sizeof(sound);
  sound.waveform=PXC_WAVE_SINE;sound.duration_ms=100;
  sound.frequency_hz=440;sound.gain=0.5f;
  CHECK(api->sonic_play(ctx,&sound)==PLF_OK);
  int16_t samples[256*2]={0};
  CHECK(api->sonic_mix(ctx,samples,256,100)==PLF_OK);
  unsigned nonzero=0;
  for(unsigned i=0;i<512;++i)if(samples[i])++nonzero;
  CHECK(nonzero>0);
  pxc_qualification_requirements req={0};
  req.struct_size=sizeof(req);
  req.requested_gates=PXC_GATE_FRAME|PXC_GATE_GPU|PXC_GATE_ABI;
  req.min_frame_samples=8;
  req.max_frame_p95_ns=16666666;
  req.max_frame_p99_ns=20000000;
  req.max_gpu_p95_ns=8000000;
  pxc_qualification_verdict verdict={0};verdict.struct_size=sizeof(verdict);
  CHECK(api->qualification_evaluate(ctx,&req,&verdict)==PLF_OK);
  CHECK(verdict.unmeasured_gates==(PXC_GATE_FRAME|PXC_GATE_GPU));
  CHECK((verdict.passed_gates&PXC_GATE_ABI)!=0);
  CHECK(api->node_remove(ctx,root.id)==PLF_OK);
  child.struct_size=sizeof(child);
  CHECK(api->node_get(ctx,child.id,&child)==PLF_NOT_FOUND);
  CHECK(api->destroy_checked(&ctx)==PLF_OK && !ctx);
  CHECK(bridge_api->destroy_checked(&bridge)==PLF_OK);
  CHECK(kernel->stop(ee)==PLF_OK);
  CHECK(kernel->destroy_checked(&ee)==PLF_OK);
  CHECK(platform->destroy_checked(&host,1000)==PLF_OK);
  puts("Composition current ABI Unicode atlas, GPU fallback, CPU cache, scene hierarchy, sonic and evidence gates PASS");
  return 0;
}
