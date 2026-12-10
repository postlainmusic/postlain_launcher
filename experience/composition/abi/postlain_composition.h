#ifndef POSTLAIN_COMPOSITION_H
#define POSTLAIN_COMPOSITION_H
/* POSTLAIN Experience Composition runtime, C99 ABI 1.0.
 * Independent library above Experience Kernel + Technology Bridge. App owns
 * both handles and outlives this runtime. Owner thread only, no reentrancy.
 * All output pointers are borrowed until next frame or engine destroy.
 * A Vulkan present returns NOT_FOUND on unsupported hosts, never fakes GPU.
 */
#include "experience/bridge/abi/postlain_technology_bridge.h"
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { PXC_ABI_MAJOR=1, PXC_ABI_MINOR=3, PXC_MAX_NODES=512,
       PXC_MAX_STYLES=64, PXC_MAX_TEXTURES=32, PXC_MAX_MOTIONS=128,
       PXC_MAX_VOICES=32, PXC_MAX_HAPTICS=32, PXC_MAX_FRAME_SAMPLES=256 };
typedef struct pxc_runtime pxc_runtime;
enum { PXC_NODE_LAYER=1, PXC_NODE_PANEL=2, PXC_NODE_TEXT=3,
       PXC_NODE_IMAGE=4, PXC_NODE_BUTTON=5 };
enum { PXC_VISIBLE=1, PXC_FOCUSABLE=2, PXC_CLIP_CHILDREN=4,
       PXC_DISABLED=8, PXC_ACCESSIBLE=16 };
enum { PXC_PROPERTY_X=1, PXC_PROPERTY_Y=2, PXC_PROPERTY_OPACITY=3,
       PXC_PROPERTY_WIDTH=4, PXC_PROPERTY_HEIGHT=5 };
enum { PXC_EASE_LINEAR=0, PXC_EASE_CUBIC=1, PXC_EASE_SPRING=2 };
enum { PXC_INPUT_DOWN=1, PXC_INPUT_UP=2, PXC_INPUT_MOVE=3 };
enum { PXC_ACTION_FOCUS=1, PXC_ACTION_ACTIVATE=2, PXC_ACTION_BACK=3,
       PXC_ACTION_POINTER=4 };
enum { PXC_FOCUS_LEFT=1, PXC_FOCUS_RIGHT=2, PXC_FOCUS_UP=3, PXC_FOCUS_DOWN=4 };
/* Opt-in GPU scene path. CPU remains default for ABI 1.0 clients, whose
 * pxc_frame.rgba8 always contains pixel data. GPU mode returns NULL pixels
 * for renderable instanced scenes and supplies the real WSI scene on present. */
enum { PXC_RENDER_CPU=0, PXC_RENDER_GPU_AUTO=1,
       PXC_RENDER_GPU_REQUIRED=2 };
enum { PXC_WAVE_SINE=1, PXC_WAVE_TRIANGLE=2, PXC_WAVE_NOISE=3 };
enum { PXC_COMPONENT_BUTTON=1, PXC_COMPONENT_CARD=2, PXC_COMPONENT_LABEL=3,
       PXC_COMPONENT_IMAGE=4 };
enum { PXC_PREFERENCE_BALANCED=0, PXC_PREFERENCE_FPS=1, PXC_PREFERENCE_QUALITY=2 };
enum { PXC_GATE_FRAME=1u, PXC_GATE_GPU=2u, PXC_GATE_MEMORY=4u,
       PXC_GATE_THERMAL=8u, PXC_GATE_ENERGY=16u, PXC_GATE_RECOVERY=32u,
       PXC_GATE_AUDIO=64u, PXC_GATE_ABI=128u, PXC_GATE_PRESENT=256u };
enum { PXC_EVIDENCE_HOST_FRAME=1, PXC_EVIDENCE_GPU_SAMPLE=2,
       PXC_EVIDENCE_AUDIO_OUTPUT=4, PXC_EVIDENCE_DEVICE_RUNTIME=8 };
typedef struct pxc_config {
  uint32_t struct_size, width, height, max_nodes;
  uint32_t max_motions, max_voices, sample_rate, reserved;
  uint64_t memory_budget_bytes;
  ple_engine* experience; /* borrowed: prepared, caller manages lifecycle */
  plt_bridge* technology; /* borrowed and optional: NULL means no presentation */
} pxc_config;
typedef struct pxc_node {
  uint32_t struct_size, kind, flags, rgba;
  uint64_t id, parent, texture_id;
  uint32_t style_id, reserved;
  float x,y,width,height,z,opacity,corner_radius,scale;
  char accessible_name[96]; /* zero-terminated, bound within storage */
} pxc_node;
typedef struct pxc_style {
  uint32_t struct_size, token_id, color_start, color_end;
  float gradient_angle, highlight, shadow, corner_radius;
} pxc_style;
/* Scene-wide chromatic/lighting design profile. Values are bounded and
 * explicitly color-managed for the software compositor's RGBA8 output. */
typedef struct pxc_visual_profile {
  uint32_t struct_size, background_rgba, reserved[2];
  float exposure_stops, contrast, saturation, grain, chromatic_shift;
} pxc_visual_profile;
typedef struct pxc_texture {
  uint32_t struct_size, width, height, stride_bytes;
  uint64_t id;
  const uint8_t* rgba8; /* copied into bounded engine ownership */
} pxc_texture;
typedef struct pxc_bitmap_font {
  uint32_t struct_size, glyph_width, glyph_height, columns;
  uint32_t first_codepoint, glyph_count, stride_bytes, reserved;
  const uint8_t* alpha8; /* copied, top-left origin grid atlas */
} pxc_bitmap_font;
/* ABI 1.2 sparse Unicode fallback. Each cell maps explicitly to a Unicode
 * scalar, so clients can add Vietnamese or other scripts without allocating
 * the unused codepoint range between ASCII and those glyphs. */
typedef struct pxc_glyph_atlas {
  uint32_t struct_size, glyph_width, glyph_height, columns;
  uint32_t glyph_count, stride_bytes, reserved[2];
  const uint32_t* codepoints; /* glyph_count entries, copied */
  const uint8_t* alpha8;      /* copied grid in the same order */
} pxc_glyph_atlas;
typedef struct pxc_motion {
  uint32_t struct_size, property, easing, reserved;
  uint64_t id, node, start_ns, duration_ns;
  float destination, stiffness, damping;
} pxc_motion;
typedef struct pxc_input {
  uint32_t struct_size, kind, code, action;
  uint64_t timestamp_ns;
  float x,y;
  int64_t value;
} pxc_input;
typedef struct pxc_action {
  uint32_t struct_size, kind, code, reserved;
  uint64_t node, timestamp_ns;
  float x,y;
} pxc_action;
typedef struct pxc_remap {
  uint32_t struct_size, source_code, mapped_code, reserved;
} pxc_remap;
typedef struct pxc_sonic_cue {
  uint32_t struct_size, waveform, duration_ms, reserved;
  uint64_t start_ns, id;
  float frequency_hz, gain, pan, attack_ms, release_ms;
} pxc_sonic_cue;
typedef struct pxc_haptic_cue {
  uint32_t struct_size, effect, duration_ms, strength_per_mille;
  uint64_t when_ns;
} pxc_haptic_cue;
typedef void (*pxc_haptic_output)(void* user,uint32_t effect,
                                  uint32_t duration_ms,uint32_t strength_per_mille);
typedef struct pxc_preferences {
  uint32_t struct_size, target_fps, profile, reduce_motion;
  uint32_t quality_lock, high_contrast, sound_enabled, haptic_enabled;
} pxc_preferences;
typedef struct pxc_telemetry {
  uint32_t struct_size, thermal_pressure, energy_pressure, reserved;
  uint64_t sampled_at_ns, frame_ns, gpu_ns, cpu_ns, memory_bytes;
  uint32_t gpu_valid, power_save, reserved2[2];
} pxc_telemetry;
typedef struct pxc_frame {
  uint32_t struct_size, width, height, stride_bytes;
  const uint8_t* rgba8; /* borrowed: invalidated on next draw/destroy */
  uint64_t frame_serial, scene_revision;
  uint32_t draw_items, batches, quality_level, reserved;
} pxc_frame;
typedef struct pxc_component {
  uint32_t struct_size, kind, style_id, flags;
  uint64_t parent;
  float x,y,width,height;
  const char* label_utf8; /* borrowed only for the call, max 95 bytes */
} pxc_component;
typedef struct pxc_accessibility {
  uint32_t struct_size, role, focusable, focused;
  uint64_t node;
  float x,y,width,height;
  char name[96];
} pxc_accessibility;
/* Host-selected thresholds, never hard-coded market/device targets.
 * Gate evaluation is observational, and never executes tests itself. */
typedef struct pxc_qualification_requirements {
  uint32_t struct_size, requested_gates, min_frame_samples, reserved;
  uint64_t max_frame_p95_ns, max_frame_p99_ns, max_gpu_p95_ns;
  uint64_t max_cpu_owned_bytes;
  uint32_t max_thermal_pressure, max_energy_pressure;
} pxc_qualification_requirements;
typedef struct pxc_qualification_verdict {
  uint32_t struct_size, passed_gates, failed_gates, unmeasured_gates;
  uint32_t observed_samples, reserved[3];
} pxc_qualification_verdict;
typedef struct pxc_qualification {
  uint32_t struct_size, evidence_mask, quality_level, target_fps;
  uint32_t frame_samples, node_count, active_voices, active_motions;
  uint64_t frame_p50_ns, frame_p95_ns, frame_p99_ns, gpu_p95_ns;
  uint64_t frames_drawn, frames_submitted, frames_failed, frames_over_budget;
  uint64_t frames_throttled;
  uint32_t render_passes, reserved3;
  uint64_t cpu_bytes_owned, memory_budget_bytes, input_events_processed;
  uint64_t audio_frames_mixed, haptics_emitted, scene_revision, pending_notes;
  uint32_t surface_attached, audio_running, thermal_pressure, reserved;
  uint64_t cpu_p95_ns, experience_faults, swapchain_rebuilds;
  uint64_t audio_underruns, action_queue_drops;
  uint32_t energy_pressure, gpu_backend, experience_abi_minor, bridge_abi_minor;
  uint64_t recovery_completed, recovery_failed, last_recovery_ns;
  uint64_t gpu_scene_frames, cpu_raster_frames, reused_frames;
  uint32_t current_render_backend, requested_render_backend;
} pxc_qualification;
typedef struct pxc_api_v1 {
  uint32_t struct_size, major, minor;
  plf_status (*create)(const pxc_config*,pxc_runtime**);
  plf_status (*destroy_checked)(pxc_runtime**);
  plf_status (*node_upsert)(pxc_runtime*,pxc_node* inout);
  plf_status (*node_remove)(pxc_runtime*,uint64_t id);
  plf_status (*node_get)(pxc_runtime*,uint64_t id,pxc_node*);
  plf_status (*style_set)(pxc_runtime*,const pxc_style*);
  plf_status (*visual_profile_set)(pxc_runtime*,const pxc_visual_profile*);
  plf_status (*texture_set)(pxc_runtime*,const pxc_texture*);
  plf_status (*texture_remove)(pxc_runtime*,uint64_t id);
  plf_status (*font_set)(pxc_runtime*,const pxc_bitmap_font*);
  plf_status (*text_set)(pxc_runtime*,uint64_t node,const char* utf8,size_t length);
  plf_status (*focus_set)(pxc_runtime*,uint64_t id);
  plf_status (*focus_move)(pxc_runtime*,uint32_t direction,uint64_t* new_focus);
  plf_status (*remap_set)(pxc_runtime*,const pxc_remap*);
  plf_status (*input)(pxc_runtime*,const pxc_input*);
  plf_status (*input_drain)(pxc_runtime*,uint32_t max_events,uint32_t* processed);
  plf_status (*action_poll)(pxc_runtime*,pxc_action*);
  plf_status (*motion_start)(pxc_runtime*,pxc_motion* inout);
  plf_status (*motion_cancel)(pxc_runtime*,uint64_t id);
  plf_status (*timeline_tick)(pxc_runtime*,uint64_t now_ns);
  plf_status (*render)(pxc_runtime*,pxc_frame* out);
  plf_status (*present)(pxc_runtime*,uint64_t now_ns);
  plf_status (*sonic_play)(pxc_runtime*,pxc_sonic_cue* inout);
  plf_status (*sonic_mix)(pxc_runtime*,int16_t* stereo_out,uint32_t frames,
                           uint64_t start_ns);
  plf_status (*sonic_submit)(pxc_runtime*,uint32_t frames,uint64_t start_ns);
  plf_status (*haptic_schedule)(pxc_runtime*,const pxc_haptic_cue*);
  plf_status (*haptic_flush)(pxc_runtime*,uint64_t now_ns,
                             pxc_haptic_output callback,void* user);
  plf_status (*preferences_set)(pxc_runtime*,const pxc_preferences*);
  plf_status (*telemetry_feed)(pxc_runtime*,const pxc_telemetry*);
  plf_status (*component_create)(pxc_runtime*,const pxc_component*,uint64_t* id);
  plf_status (*accessibility_get)(pxc_runtime*,uint64_t id,pxc_accessibility*);
  /* Engineering evidence snapshot. Does not execute or falsely PASS tests. */
  plf_status (*qualification)(pxc_runtime*,pxc_qualification*);
  /* START before fault injection, COMPLETE after a real EE fault + recovery
   * and newer surface lease. Only observes EE state; never injects a fault. */
  plf_status (*recovery_checkpoint)(pxc_runtime*,uint32_t begin,uint64_t now_ns);
  plf_status (*qualification_evaluate)(pxc_runtime*,
    const pxc_qualification_requirements*,pxc_qualification_verdict*);
  /* 1.1 opt-in: GPU scene is valid only for fully supported node/material
   * combinations. AUTO falls back to the CPU software compositor.
   * REQUIRED returns NOT_FOUND when full scene GPU fidelity is unavailable.
   * Changing mode invalidates cached render output but not scene identity. */
  plf_status (*render_mode_set)(pxc_runtime*,uint32_t mode);
  /* 1.2: optional sparse Unicode glyph coverage layered over font_set. */
  plf_status (*glyph_atlas_set)(pxc_runtime*,const pxc_glyph_atlas*);
} pxc_api_v1;
const pxc_api_v1* pxc_get_api(uint32_t major,uint32_t minimum_minor);
#ifdef __cplusplus
}
#endif
#endif
