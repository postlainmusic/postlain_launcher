#include "product/application/platform_services.hpp"
#include "product/application/theme_runtime.hpp"
#include "product/application/motion_runtime.hpp"
#include "product/application/media_runtime.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x);return 1;}}while(false)
using namespace postlain::product;
int main(){
 ScopedStorage st("/data/launcherdata");std::string p;CHECK(st.resolve({"home","state.bin",ResourceScheme::Module,1024},p)==PLF_OK);CHECK(p.find("modules/home/state.bin")!=std::string::npos);CHECK(st.resolve({"home","../bad",ResourceScheme::Module,0},p)==PLF_INVALID_ARGUMENT);
 NetworkBroker n;NetworkTicket t;CHECK(n.admit({"search","https://example.invalid/search","GET",1000,4096},t)==PLF_OK);CHECK(n.cancel(t)==PLF_OK);
 PlatformEventBus e;CHECK(e.publish(SystemEvent::Theme,2)==PLF_OK);PlatformEvent ev{};CHECK(e.poll(ev)&&ev.type==SystemEvent::Theme);
 BudgetTree b;CHECK(b.assign("home","",{100,50,1000,500,500,100,16000})==PLF_OK);CHECK(b.assign("search","home",{50,10,200,200,100,50,16000})==PLF_OK);CHECK(b.assign("bad","home",{200,10,200,200,100,50,16000})==PLF_INVALID_ARGUMENT);
 ThemeRuntime th;CHECK(th.activate("theme.cosmic",1,{{"color.accent",ThemeValueKind::Color,0x5267ffff,0,{}}})==PLF_OK);CHECK(th.token("color.accent"));
 MotionRuntime mo;CHECK(mo.define({"fade",MotionProperty::Opacity,MotionCurve::EaseInOut,false,{{0,0},{500,1}}})==PLF_OK);CHECK(mo.sample("fade",500)==1.f);CHECK(mo.sample("fade",100,true)==1.f);
 MediaRuntime mr;uint64_t id=0;CHECK(mr.open({"media","module://media/intro.mp4",MediaKind::Video,false,false},10000,id)==PLF_OK);CHECK(mr.play(id)==PLF_OK);CHECK(mr.pause(id)==PLF_OK);CHECK(mr.seek(id,5000)==PLF_OK);CHECK(mr.close(id)==PLF_OK);
 return 0;
}
