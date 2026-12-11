#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class MotionProperty:uint8_t{Opacity=1,TranslateX,TranslateY,Scale,Rotation,Blur,ChromaticShift};
enum class MotionCurve:uint8_t{Linear=1,EaseIn,EaseOut,EaseInOut,Spring};
struct MotionKeyframe{uint32_t at_ms=0;float value=0;};
struct MotionTrack{std::string id;MotionProperty property=MotionProperty::Opacity;MotionCurve curve=MotionCurve::EaseInOut;bool loop=false;std::vector<MotionKeyframe> keys;};
class MotionRuntime final{std::vector<MotionTrack> tracks_;public:[[nodiscard]] plf_status define(MotionTrack);[[nodiscard]] float sample(std::string_view,uint32_t,bool reduced_motion=false)const noexcept;};
}
