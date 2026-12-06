#include "product/application/visual_semantics.hpp"
#include "product/application/experience_flow.hpp"
#include "product/application/sonic.hpp"
#include <array>
int main(){using namespace postlain::product;AccessibilityPrefs p;
 if(typography(TextRole::Display).size_sp<=typography(TextRole::Body).size_sp)return 1;
 if(icon_semantic_name(IconRole::Modules)[0]=='u')return 2;
 auto m=motion_sample(MotionKind::Transition,140,p);if(m.progress<=0||m.progress>=1)return 3;
 p.reduced_motion=true;if(motion_sample(MotionKind::Transition,0,p).progress!=1.0f)return 4;
 std::array<int16_t,12000> pcm{};if(!render_sonic_cue(SonicCue::Confirm,pcm.data(),pcm.size(),48000,false))return 5;
 if(render_sonic_cue(SonicCue::Warning,pcm.data(),pcm.size(),48000,true)!=0)return 6;return 0;}
