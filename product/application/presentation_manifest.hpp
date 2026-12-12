#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class PresentationElementKind:uint8_t{Text=1,Button=2,Image=3,Container=4,List=5,Overlay=6,Surface=7};
enum class PresentationMaterial:uint8_t{Text=1,Primary=2,Quiet=3,Image=4,Custom=5};
enum class PresentationLayout:uint8_t{Absolute=0,Column=1,Row=2,Grid=3};
struct PresentationElement{
 uint64_t key=0,parent_key=1;PresentationElementKind kind=PresentationElementKind::Text;PresentationMaterial material=PresentationMaterial::Text;PresentationLayout layout=PresentationLayout::Absolute;
 std::string text,text_controller,text_touch,action,payload,resource,accessibility_label,style_token,font_token,enter_motion,exit_motion;
 float x=.5f,y=.5f,w=1.f,h=48.f,opacity=1.f,scale=1.f,rotation=0.f,gap=0.f,corner_radius=0.f;uint32_t columns=1;bool centered=false,wrap=false,clip=false;
};
struct PresentationState{std::string id,transition_in,transition_out,background_token,gate,condition;uint32_t transition_ms=360;uint64_t duration_ns=0;bool first_run_only=false;std::vector<PresentationElement> elements;};
struct PresentationBackground{std::string motion,continuity;float motion_intensity=0,motion_speed_hz=0,wave_cycles_x=0,wave_cycles_y=0;std::vector<uint32_t> palette;};
struct PresentationManifest{std::string id;uint32_t contract_version=0,host_abi_major=0,minimum_host_abi_minor=0,minimum_foundation_release=141;PresentationBackground background{};std::vector<std::string> capabilities;std::vector<PresentationState> states;};
[[nodiscard]] plf_status parse_presentation_manifest(const std::string& json,PresentationManifest& out)noexcept;
[[nodiscard]] plf_status parse_presentation_states(const std::string& json,std::vector<PresentationState>& out)noexcept;
[[nodiscard]] const PresentationState* find_presentation_state(const std::vector<PresentationState>& states,std::string_view id)noexcept;
}
