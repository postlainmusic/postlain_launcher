#include "product/application/presentation_manifest.hpp"
#include "product/application/experience_state_machine.hpp"
#include <fstream>
#include <iterator>
#include <iostream>
#define C(x) do{if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<"\n";return 1;}}while(0)
using namespace postlain::product;
int main(){
  for(auto file:{"modules/startup/postlain.startup.json","modules/startup/postlain.startup.host1.json","product/android/src/main/assets/postlain_startup.json"}){
    std::ifstream f(file);std::string s((std::istreambuf_iterator<char>(f)),{});PresentationManifest m;
    C(parse_presentation_manifest(s,m)==PLF_OK);
    C(!m.states.empty());
    if(std::string_view(file).starts_with("product/")){
      C(m.states.size()==5);
      C(m.states[1].elements.at(1).text=="Sản phẩm này không phải là thuốc");
      C(m.states[2].elements.at(2).action=="host.identity.google_sign_in");
      C(m.states[2].elements.at(3).payload=="https://postlain.com/terms");
      C(m.states[2].elements.at(4).payload=="https://postlain.com/privacy");
      C(m.states[4].elements.at(0).resource=="system://app-icon");
    }
    if(!m.wave.enabled)continue;
    std::vector<int16_t> pcm(startup_chime_frames(48000,m.sonic));
    C(pcm.size()>0&&render_startup_chime(pcm.data(),pcm.size(),48000,m.sonic)==pcm.size());
    C(pcm.front()==0&&std::any_of(pcm.begin(),pcm.end(),[](auto sample){return sample!=0;}));
    auto muted=m.sonic;muted.enabled=false;C(startup_chime_frames(48000,muted)==0);
    std::array<uint8_t,kWaveBytes> a{},b{},c{};
    render_home(a.data());
    for(unsigned palette=1;palette<=3;palette++){
        render_home(b.data(),kWaveWidth,kWaveHeight,palette);
        C(a!=b);for(size_t k=3;k<b.size();k+=4)C(b[k]==255);
    }
    render_wave(m.wave,0,a.data());render_wave(m.wave,1,b.data());render_wave(m.wave,0,c.data());
    C(a==c);C(a!=b);for(size_t k=3;k<a.size();k+=4)C(a[k]==255);
    for(auto dim:{std::pair{360.f,640.f},std::pair{568.f,1280.f},std::pair{640.f,360.f},std::pair{2436.f,1080.f}}){
      for(auto& st:m.states)for(auto& el:st.elements){auto k=startup_bounds(dim.first,dim.second,el.x,el.y,el.w,el.h,el.centered);C(k.x>=0&&k.y>=0&&k.x+k.w<=dim.first&&k.y+k.h<=dim.second);}
    }
    std::vector<ExperienceState> states;
    for(auto& st:m.states)states.push_back({st.id,st.duration_ns,st.gate=="timer"?StateGate::None:st.gate=="host.identity.verified"?StateGate::IdentityVerified:StateGate::EnterAndReady,st.first_run_only});
    ExperienceStateMachine fsm;C(fsm.configure(states)==PLF_OK);
    const auto boot=1+m.states[0].duration_ns;const auto warning=boot+m.states[1].duration_ns;
    fsm.begin(1,false);C(fsm.state()=="boot");C(fsm.update(boot,true)&&fsm.state()=="warning");
    C(fsm.update(warning,true)&&fsm.state()=="identity");fsm.identity_verified(warning);C(fsm.state()=="profile");C(!fsm.update(warning+1,true));fsm.request_enter();C(fsm.update(warning+2,true)&&fsm.state()=="entry");fsm.request_enter();C(fsm.update(warning+3,true)&&fsm.complete());
    fsm.begin(1,true);C(fsm.state()=="boot");C(fsm.update(boot,true)&&fsm.state()=="entry");fsm.request_enter();C(fsm.update(boot+1,true)&&fsm.complete());
  }
  std::cout<<"legacy + minor-1 manifest, wave continuity, bounds and first/return flows PASS\n";
}
