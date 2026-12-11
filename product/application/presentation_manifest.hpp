#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class PresentationElementKind:uint8_t{Text=1,Button=2,Image=3};
struct PresentationElement{uint64_t key=0;PresentationElementKind kind=PresentationElementKind::Text;std::string text,text_controller,text_touch,action,payload,resource,accessibility_label;float x=.5f,y=.5f,w=1.f,h=48.f;bool centered=false,wrap=false;};
struct PresentationState{std::string id;std::vector<PresentationElement> elements;};
[[nodiscard]] plf_status parse_presentation_states(const std::string& json,std::vector<PresentationState>& out)noexcept;
[[nodiscard]] const PresentationState* find_presentation_state(const std::vector<PresentationState>& states,std::string_view id)noexcept;
}
