#include <jni.h>
#include <android/native_window_jni.h>
#include <android/native_window.h>
#include <android/log.h>
#include <cstdio>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstddef>
#include <new>
#include <exception>
#include <vector>
#include "platform/adapters/android/postlain_android_adapter.h"
#include "product/application/native_application_host.hpp"
#include "product/application/content_library.hpp"
#include "product/application/layout.hpp"
#include "product/application/experience_contract.hpp"
#include "product/application/input_mode.hpp"
#include "product/application/design_tokens.hpp"
#include "product/application/experience_flow.hpp"
#include "product/application/experience_state_machine.hpp"
#include "product/application/presentation_manifest.hpp"
#include "product/application/resource_resolver.hpp"
#include "product/application/texture_cache.hpp"
#include "product/application/sonic.hpp"
#include "product/application/accessibility.hpp"
#include "product/application/controller_map.hpp"
#include "product/application/settings_model.hpp"
#include "product/application/universal_search.hpp"
#include "product/application/gaming.hpp"
#include "product/application/installed_library.hpp"
#include "product/application/technology_center.hpp"
#include "product/application/technology_bridge.hpp"
#include "product/application/universal_hub.hpp"
#include "product/application/notification_center.hpp"
#include "product/application/session_state.hpp"
#include "product/application/spaces.hpp"
#include "product/application/module_manager.hpp"
#include "product/application/module_runtime.hpp"
#include "product/application/distribution_runtime.hpp"
#include "product/application/distribution_transaction.hpp"
#include "product/application/readiness.hpp"
#include "product/application/recovery.hpp"
#include "product/application/action_registry.hpp"
#include "product/application/host_capabilities.hpp"
#include "product/application/event_bus.hpp"
#include <string>
#include "framework/ui/abi/postlain_ui.h"
#include "framework/navigation/abi/postlain_navigation.h"
#include "framework/settings/abi/postlain_settings.h"
namespace {
struct R {
    plp_android_state as{};
    plp_adapter_v1 adapter{};
    postlain::product::NativeApplicationHost host{};
    pxc_runtime* comp=nullptr;
    pfu_session* ui=nullptr;
    const pfu_api_v1* uapi=nullptr;
    uint32_t w=0,h=0;
    bool first=false,scene=false;
    ANativeWindow* window=nullptr;
    pfn_navigation* nav=nullptr;
    const pfn_api_v1* napi=nullptr;
    pfs_settings* settings=nullptr;
    const pfs_api_v1* sapi=nullptr;
    int command=0;
    bool high_contrast=false;
    postlain::product::ContentLibrary lib{};
    size_t page=0;
    std::string open_uri{};
    bool lib_dirty=false,lib_rejected=false;
    postlain::product::ReadinessGate gate{};
    postlain::product::ModePreference mode=postlain::product::ModePreference::Personal;
    postlain::product::ControllerFamily family=postlain::product::ControllerFamily::Generic;
    postlain::product::InputModeTracker input{};
    postlain::product::RuntimeIdentityProvider identity_provider{};
    postlain::product::IdentityGate identity{identity_provider};
    bool identity_attempted=false,haptic_pending=false;
    bool startup_module_valid=false;
    std::string startup_module{};
    postlain::product::AccessibilityPrefs a11y{};
    postlain::product::ExperienceStateMachine startup_machine{};
    std::vector<postlain::product::PresentationState> startup_states{};
    postlain::product::PresentationBackground startup_background{};
    std::array<float,8192> wave_x_sin{},wave_x_cos{};
    std::string startup_scene_state{};
    uint64_t current_frame_ns=0;
    bool startup_scene_exiting=false;
    postlain::product::ResourceResolver resources{16u*1024u*1024u};
    postlain::product::TextureCache textures{64};
    bool startup_machine_ready=false,startup_started=false;
    uint32_t tip_seen=0;
    postlain::product::Tip shown_tip=postlain::product::Tip::None;
    std::string search_query{};
    postlain::product::UniversalSearch search{};
    postlain::product::SettingsUndo settings_undo{};
    size_t settings_focus=SIZE_MAX;
    postlain::product::GameHub games{};
    postlain::product::InstalledLibrary installed{};
    std::string launch_package{};
    postlain::product::TechnologyCenter technology{};
    postlain::product::NotificationCenter notices{};
    postlain::product::SessionResume resume{};
    postlain::product::ProductivityWorkspace workspace{};
    uint64_t session_seq=0;
    postlain::product::ModuleManager modules{};
    postlain::product::ModuleRuntime module_runtime{};
    postlain::product::DistributionTransaction distribution{&module_runtime};
    bool module_runtime_ready=false,distribution_pending=false;
    bool overlay_capability=false,notification_capability=false;
    postlain::product::ActionRegistry actions{postlain::product::HostCapabilityManifest::kCapabilities};
    postlain::product::EventBus events{};
    postlain::product::HostAction pending_host_action=static_cast<postlain::product::HostAction>(0);
    std::string pending_host_payload{};
    std::vector<uint8_t> startup_icon_rgba{};
    uint32_t startup_icon_w=0,startup_icon_h=0;
};
// Owner-thread only (Activity main thread); survives session recreation so retry streaks are bounded.
postlain::product::RecoveryManager g_recovery;
plf_string_view sv(const char*s){return{s,std::strlen(s)};}
pfu_element el(uint64_t k,uint64_t p,uint32_t kind,uint32_t flags,float x,float y,float w,float h,const char*l){pfu_element e{};e.struct_size=sizeof(e);e.key=k;e.parent_key=p;e.kind=kind;e.flags=flags;e.x=x;e.y=y;e.width=w;e.height=h;e.label=sv(l);e.style_id=1;return e;}

// Preserve valid UTF-8 at the Product boundary. Composition ABI 1.2 provides
// sparse Unicode glyph atlases; missing glyph fallback is a renderer concern,
// never destructive ASCII replacement in the host.
std::string ascii_label(const std::string& in,size_t max_chars){
    std::string out;out.reserve(std::min<size_t>(in.size(),95));size_t cp=0;
    for(size_t i=0;i<in.size()&&cp<max_chars&&out.size()<95;){
        const unsigned char c=static_cast<unsigned char>(in[i]);size_t n=c<0x80?1:((c&0xe0)==0xc0?2:((c&0xf0)==0xe0?3:4));
        if(i+n>in.size()||out.size()+n>95)break;
        bool valid=n>0;for(size_t j=1;j<n&&valid;++j)valid=(static_cast<unsigned char>(in[i+j])&0xc0)==0x80;
        if(!valid){++i;continue;}out.append(in,i,n);i+=n;++cp;
    }
    if(in.size()>out.size()&&out.size()+3<=95)out+="...";
    return out;
}
size_t label_chars(float width){return width>64.f?size_t(width/24.f)-1:3;}
pfu_element el_s(uint64_t k,uint64_t p,uint32_t kind,uint32_t flags,float x,float y,float w,float h,const std::string& l){
    auto e=el(k,p,kind,flags,x,y,w,h,"");e.label={l.data(),l.size()};return e;
}
pfu_element startup_el(uint64_t k,uint64_t p,uint32_t kind,uint32_t flags,float x,float y,float w,float h,const std::string& l,uint32_t style){
    auto e=el_s(k,p,kind,flags,x,y,w,h,l);e.style_id=style;return e;
}
// Labels are copied by reconcile, but the views must stay valid until then: callers reserve capacity first.

const std::string& keep(std::vector<std::string>& t,std::string s){t.push_back(std::move(s));return t.back();}

std::vector<std::string> startup_lines(const std::string& text,size_t max_codepoints,size_t max_lines){
    std::vector<std::string> lines;std::string line;size_t cp=0,last_space=std::string::npos;
    auto flush=[&](){if(!line.empty()){lines.push_back(line);line.clear();cp=0;last_space=std::string::npos;}};
    for(size_t i=0;i<text.size()&&lines.size()<max_lines;){
        const size_t start=i;unsigned char c=static_cast<unsigned char>(text[i]);size_t n=(c<0x80)?1:((c&0xE0)==0xC0?2:((c&0xF0)==0xE0?3:4));
        if(i+n>text.size())n=1;
        if(c=='\n'){flush();++i;continue;}
        if(cp>=max_codepoints&&last_space!=std::string::npos){
            std::string tail=line.substr(last_space+1);line.resize(last_space);flush();line=std::move(tail);
            cp=0;for(size_t j=0;j<line.size();++j)if((static_cast<unsigned char>(line[j])&0xC0)!=0x80)++cp;
            last_space=std::string::npos;
        }
        line.append(text,start,n);if(c==' ')last_space=line.size()-1;++cp;i+=n;
    }
    if(lines.size()<max_lines)flush();
    return lines;
}
void startup_elements(R& r,std::vector<pfu_element>& e,std::vector<std::string>& text,float W,float H){
    using namespace postlain::product;if(!r.startup_module_valid)return;
    const auto* state=find_presentation_state(r.startup_states,r.startup_machine.state());if(!state)return;
    const float content=std::min(W*.72f,920.f),left=(W-content)*.5f;
    for(const auto& d:state->elements){
        float w=d.w<=1.f?content*d.w:d.w,h=d.h,x=d.x<=1.f?left+content*d.x:d.x,y=d.y<=1.f?H*d.y:d.y;
        if(d.centered)x-=w*.5f;
        if(d.kind==PresentationElementKind::Image){
            const auto* image=r.resources.resolve_image(d.resource);if(!image)continue;
            auto item=el(d.key,1,PXC_COMPONENT_IMAGE,PXC_VISIBLE|PXC_ACCESSIBLE,x,y,w,h,d.accessibility_label.c_str());item.style_id=4;e.push_back(item);continue;
        }
        std::string label=!d.text.empty()?d.text:(r.input.mode()==InputMode::Gamepad?d.text_controller:d.text_touch);
        const bool button=d.kind==PresentationElementKind::Button;
        const uint32_t kind=button?PXC_COMPONENT_BUTTON:PXC_COMPONENT_LABEL;
        const uint32_t flags=button?(PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE):PXC_VISIBLE;
        uint32_t style=2;
        if(d.material==PresentationMaterial::Primary||d.style_token=="primary")style=3;
        else if(d.material==PresentationMaterial::Quiet||d.material==PresentationMaterial::Image||
                d.style_token=="quiet"||d.style_token=="image")style=4;
        else if(button)style=4;
        if(d.wrap){
            auto lines=startup_lines(label,std::max<size_t>(24,size_t(w/13.f)),4);
            const float line_h=std::clamp(h/std::max<size_t>(1,lines.size()),34.f,54.f);
            const float block_h=line_h*float(lines.size()),start_y=y+(h-block_h)*.5f;
            for(size_t i=0;i<lines.size();++i)e.push_back(startup_el(d.key+i,1,kind,flags,x,start_y+float(i)*line_h,w,line_h,keep(text,lines[i]),style));
        }else e.push_back(startup_el(d.key,1,kind,flags,x,y,w,h,keep(text,label),style));
    }
}
void apply_startup_wave(R& r,uint8_t* pixels,uint32_t width,uint32_t height,
                        size_t stride,uint64_t now) noexcept {
    const auto& background=r.startup_background;
    if(background.palette.size()<2||background.motion_intensity<=0.f||
       !pixels||width>r.wave_x_sin.size()||height==0)return;
    constexpr double pi=3.14159265358979323846;
    const bool reduced=postlain::product::motion_duration_ms(
        postlain::product::MotionKind::Ambient,r.a11y)==0;
    const double phase=reduced?0.0:
        std::fmod(static_cast<double>(now)*1.0e-9*2.0*pi*background.motion_speed_hz,2.0*pi);
    const float amplitude=std::clamp(background.motion_intensity*.30f,0.f,.30f);
    for(uint32_t y=0;y<height;++y){
        const double vertical=2.0*pi*background.wave_cycles_y*
            static_cast<double>(y)/static_cast<double>(height);
        const float sy=static_cast<float>(std::sin(vertical+phase));
        const float cy=static_cast<float>(std::cos(vertical+phase));
        auto* row=pixels+size_t(y)*stride;
        for(uint32_t x=0;x<width;++x){
            const float wave=(r.wave_x_sin[x]*cy+r.wave_x_cos[x]*sy+1.f)*.5f;
            const float light=wave*wave*amplitude;
            if(light<.001f)continue;
            const float position=width>1?
                static_cast<float>(x)*static_cast<float>(background.palette.size()-1)/
                    static_cast<float>(width-1):0.f;
            const size_t index=std::min<size_t>(static_cast<size_t>(position),
                                                background.palette.size()-2);
            const float mix=position-static_cast<float>(index);
            const uint32_t first=background.palette[index],second=background.palette[index+1];
            uint8_t* pixel=row+size_t(x)*4u;
            const float luminance=(54.f*pixel[0]+183.f*pixel[1]+19.f*pixel[2])/256.f;
            const float alpha=light*std::clamp(1.f-luminance/192.f,0.f,1.f);
            const uint8_t channels[3]={
                static_cast<uint8_t>((first>>24)&0xffu),
                static_cast<uint8_t>((first>>16)&0xffu),
                static_cast<uint8_t>((first>>8)&0xffu)};
            const uint8_t next[3]={
                static_cast<uint8_t>((second>>24)&0xffu),
                static_cast<uint8_t>((second>>16)&0xffu),
                static_cast<uint8_t>((second>>8)&0xffu)};
            for(size_t channel=0;channel<3;++channel){
                const float target=static_cast<float>(channels[channel])+
                    (static_cast<float>(next[channel])-channels[channel])*mix;
                pixel[channel]=static_cast<uint8_t>(std::clamp(
                    static_cast<float>(pixel[channel])*(1.f-alpha)+target*alpha,0.f,255.f));
            }
        }
    }
}
constexpr uint64_t kKeyNoticeBase=7000,kKeyHubBase=6000,kKeyOverlay=36,kKeyNotifications=35,kKeyGameHub=31,kKeyWorkspace=34,kKeySpaceBase=5000,kKeyQuickPlay=32,kKeyGameBase=4000,kKeyUndo=89,kKeyIdentityRefresh=94,kKeyIdentityTransfer=95,kKeyIdentityReceive=96,kKeyIdentitySignOut=97,kKeySearchResultBase=3000,kKeySettingsList=53,kKeySettings=73,kKeySettingBase=80,kKeyMode=70,kKeyContinue=30,kKeyAdd=63,kKeyMore=64,kKeyOpen=1000,kKeyRemove=2000;
constexpr uint32_t kFocusable=PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE;
postlain::product::Layout current_layout(const R& r){return postlain::product::compute_layout(r.mode==postlain::product::ModePreference::Console?postlain::product::Mode::Console:postlain::product::Mode::Personal,r.w,r.h,r.a11y.ui_scale);}
void library_elements(R& r,std::vector<pfu_element>& e,std::vector<std::string>& text){
    using namespace postlain::product;
    const Layout l=current_layout(r);const float W=float(r.w),H=float(r.h);
    const auto& all=r.lib.entries();
    const auto order=r.lib.search(r.search_query);
    const auto unified=r.search.query(r.search_query,r.lib,r.mode==ModePreference::Console?Mode::Console:Mode::Personal);
    const bool searching=!r.search_query.empty();
    const Page pg=paginate(searching?unified.size():order.size(),l.per_page(),r.page);
    r.page=pg.page;
    text.clear();text.reserve(l.per_page()+6);
    const float usable=W-2*l.margin;
    e.push_back(el(60,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,l.margin,.05f*H,usable,40,"Universal Library"));
    const std::string status=searching?(unified.empty()?"No results for "+r.search_query:std::to_string(unified.size())+" result(s) for "+r.search_query):(all.empty()?"No content yet. Add a file; nothing is scanned automatically.":std::to_string(all.size())+" item(s), page "+std::to_string(pg.page+1)+"/"+std::to_string(pg.pages));
    e.push_back(el_s(61,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,l.margin,.13f*H,usable,32,keep(text,ascii_label(status,label_chars(usable)))));
    const float bw=usable/3.f-6.f,by=.18f*H,bh=std::max(34.f,.07f*H);
    e.push_back(el(kKeyAdd,1,PXC_COMPONENT_BUTTON,kFocusable,l.margin,by,bw,bh,"Add file"));
    e.push_back(el(kKeyMore,1,PXC_COMPONENT_BUTTON,kFocusable,l.margin+usable/3.f,by,bw,bh,r.search_query.empty()?"Search":"Clear search"));
    e.push_back(el(62,1,PXC_COMPONENT_BUTTON,kFocusable,l.margin+2*usable/3.f,by,bw,bh,"Home"));
    const float cell=usable/float(l.columns);
    for(size_t i=0;i<pg.count;++i){
        const float x=l.margin+float(i%l.columns)*cell,y=l.top+float(i/l.columns)*l.row_height;
        if(searching){
            const auto& result=unified[pg.first+i];
            const char* prefix=result.kind==SearchKind::Content?"Content: ":result.kind==SearchKind::Setting?"Setting: ":"Go: ";
            e.push_back(el_s(kKeySearchResultBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,x,y,cell-8.f,l.row_height-6,
                keep(text,ascii_label(std::string(prefix)+result.label,label_chars(cell-8.f)))));
        }else{
            const auto& entry=all[order[pg.first+i]];
            const float ow=cell*.78f-4.f,rw=cell*.22f-4.f;
            e.push_back(el_s(kKeyOpen+i,1,PXC_COMPONENT_BUTTON,kFocusable,x,y,ow,l.row_height-6,keep(text,ascii_label(entry.title,label_chars(ow)))));
            e.push_back(el(kKeyRemove+i,1,PXC_COMPONENT_BUTTON,kFocusable,x+cell*.78f,y,rw,l.row_height-6,"Del"));
        }
    }
}
plf_status contrast_setting(R& r,bool enabled){
    pfi_value value{};value.struct_size=sizeof(value);value.kind=PFI_BOOL;value.data.boolean=enabled?1u:0u;
    auto st=r.sapi->set(r.settings,PFS_GLOBAL,{},sv("display.high_contrast"),&value,UINT64_MAX);
    if(st!=PLF_OK)return st;
    pfs_profile profile{};profile.struct_size=sizeof(profile);
    pfs_resolution resolved{};resolved.struct_size=sizeof(resolved);
    st=r.sapi->resolve_checked(r.settings,&profile,sv("display.high_contrast"),&resolved);
    if(st==PLF_OK)r.high_contrast=resolved.value.data.boolean!=0;
    return st;
}
plf_status initialize_settings(R& r,bool contrast){
    r.sapi=pfs_get_api(PFS_ABI_MAJOR,PFS_ABI_MINOR);
    if(!r.sapi||r.sapi->struct_size<sizeof(pfs_api_v1))return PLF_INCOMPATIBLE_SERVICE;
    auto st=r.sapi->create(&r.settings);if(st!=PLF_OK)return st;
    pfs_definition def{};def.struct_size=sizeof(def);def.name=sv("display.high_contrast");
    def.default_value.struct_size=sizeof(pfi_value);def.default_value.kind=PFI_BOOL;
    def.minimum=def.default_value;def.maximum=def.default_value;def.maximum.data.boolean=1;
    st=r.sapi->define(r.settings,&def);if(st!=PLF_OK)return st;
    return contrast_setting(r,contrast);
}
plf_status initialize_navigation(R& r){
    r.napi=pfn_get_api(PFN_ABI_MAJOR,PFN_ABI_MINOR);
    if(!r.napi||r.napi->struct_size<sizeof(pfn_api_v1))return PLF_INCOMPATIBLE_SERVICE;
    auto st=r.napi->create(8,8,&r.nav);if(st!=PLF_OK)return st;
    const char* paths[]={"home","library","technology","hub","settings","gaming","workspace","notifications"};
    for(uint64_t i=0;i<8;++i){pfn_route route{};route.struct_size=sizeof(route);route.id=i+1;route.parent=i?1:0;route.link=sv(paths[i]);st=r.napi->define(r.nav,&route);if(st!=PLF_OK)return st;}
    return r.napi->enter_root(r.nav,1);
}
plf_status scene(R&r);
void game_elements(R& r,std::vector<pfu_element>& e,std::vector<std::string>& text){
    const float W=float(r.w),H=float(r.h);const auto ids=r.games.games(r.lib);const auto total=r.games.total(r.lib,r.installed);
    e.push_back(el(160,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.06f*H,.88f*W,52,"Gaming Experience"));
    e.push_back(el_s(161,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.14f*H,.88f*W,36,keep(text,std::to_string(total)+" game(s)")));
    const auto q=r.games.quick_play(r.lib,r.installed);
    if(q.installed)e.push_back(el_s(kKeyQuickPlay,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.22f*H,.88f*W,.10f*H,keep(text,ascii_label("Quick Play: "+q.installed->label,label_chars(.88f*W)))));
    else if(q.content)e.push_back(el_s(kKeyQuickPlay,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.22f*H,.88f*W,.10f*H,keep(text,ascii_label("Quick Play: "+q.content->title,label_chars(.88f*W)))));
    size_t row=0;
    for(const auto&app:r.installed.entries()){if(row==5)break;e.push_back(el_s(kKeyGameBase+row,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.36f*H+float(row)*.075f*H,.88f*W,.06f*H,keep(text,ascii_label(app.label,label_chars(.88f*W)))));++row;}
    for(size_t j=0;j<ids.size()&&row<5;++j,++row)e.push_back(el_s(kKeyGameBase+row,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.36f*H+float(row)*.075f*H,.88f*W,.06f*H,keep(text,ascii_label(r.lib.entries()[ids[j]].title,label_chars(.88f*W)))));
    e.push_back(el(kKeyOverlay,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.78f*H,.42f*W,.08f*H,"Gaming Overlay"));e.push_back(el(62,1,PXC_COMPONENT_BUTTON,kFocusable,.52f*W,.78f*H,.42f*W,.08f*H,"Back to Home"));
}
void technology_elements(R&r,std::vector<pfu_element>&e,std::vector<std::string>&text){
 const float W=float(r.w),H=float(r.h);plp_device_info d{};d.struct_size=sizeof(d);postlain::product::TechnologySnapshot snap{};
 if(r.host.context().device_info(d)==PLF_OK)snap=postlain::product::technology_from(d,nullptr,false);
 e.push_back(el(200,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.06f*H,.88f*W,52,"Technology Center"));
 const auto avail=[](postlain::product::MetricAvailability a){return a==postlain::product::MetricAvailability::Available?"Available":"Unknown";};
 e.push_back(el_s(201,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.20f*H,.88f*W,40,keep(text,std::string("CPU: ")+avail(snap.cpu))));
 e.push_back(el_s(202,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.30f*H,.88f*W,40,keep(text,std::string("Memory: ")+avail(snap.memory))));
 e.push_back(el_s(203,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.40f*H,.88f*W,40,keep(text,std::string("GPU API: ")+avail(snap.gpu))));
 e.push_back(el(204,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.50f*H,.88f*W,40,"GPU utilization: Unknown"));
 e.push_back(el(62,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.82f*H,.88f*W,.08f*H,"Back to Home"));
}
void notification_elements(R&r,std::vector<pfu_element>&e,std::vector<std::string>&text){
 const float W=float(r.w),H=float(r.h);const auto&items=r.notices.items();
 e.push_back(el(190,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.06f*H,.88f*W,52,"Notifications"));
 const size_t count=std::min<size_t>(items.size(),6);
 if(!count)e.push_back(el(191,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.20f*H,.88f*W,40,"No notifications"));
 for(size_t i=0;i<count;++i){const auto&n=items[items.size()-1-i];e.push_back(el_s(kKeyNoticeBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.18f*H+float(i)*.10f*H,.88f*W,.075f*H,keep(text,ascii_label((n.read?"":"New: ")+n.title,label_chars(.88f*W)))));}
 e.push_back(el(62,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.86f*H,.88f*W,.08f*H,"Back to Home"));
}
void hub_elements(R&r,std::vector<pfu_element>&e,std::vector<std::string>&){
 using namespace postlain::product;const float W=float(r.w),H=float(r.h);
 HubContext ctx{};ctx.console=r.mode==ModePreference::Console;ctx.notifications=r.notification_capability;ctx.library_writable=true;ctx.technology=true;
 const auto actions=hub_actions(ctx);const char*names[]={"Settings","Search","Notifications","Technology","Switch mode","Add to Library"};
 e.push_back(el(180,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.06f*H,.88f*W,52,"Universal Hub"));
 for(size_t i=0;i<actions.size();++i)e.push_back(el(kKeyHubBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.18f*H+float(i)*.10f*H,.88f*W,.075f*H,names[static_cast<unsigned>(actions[i])]));
 e.push_back(el(62,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.86f*H,.88f*W,.08f*H,"Back to Home"));
}
void settings_elements(R& r,std::vector<pfu_element>& e,std::vector<std::string>& text){
    using namespace postlain::product;
    const bool console=r.mode==ModePreference::Console;
    const Layout l=current_layout(r);const float W=float(r.w),H=float(r.h);
    const float usable=W-2*l.margin;
    SettingsState state{r.mode,r.a11y};
    state.prefs.high_contrast=r.high_contrast;
    SettingsEntry entries[4]{};
    if(settings_entries(console?Mode::Console:Mode::Personal,entries)!=4u)return;
    e.push_back(el(90,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,l.margin,.05f*H,usable,40,"Settings"));
    for(uint32_t i=0;i<4;++i){
        const char* names[]={"Mode","UI scale","High contrast","Reduced motion"};
        const float y=.20f*H+i*.14f*H;
        if(console){
            e.push_back(el(100+i,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,y,.30f*W,.09f*H,entries[i].category));
            e.push_back(el_s(kKeySettingBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,.40f*W,y,.54f*W,.09f*H,keep(text,std::string(i==r.settings_focus?"> ":"")+names[i]+": "+setting_value_text(entries[i].id,state))));
        }else{
            e.push_back(el_s(kKeySettingBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*W,y,.84f*W,.09f*H,keep(text,std::string(names[i])+": "+setting_value_text(entries[i].id,state))));
        }
    }
    if(r.settings_undo.valid)e.push_back(el(kKeyUndo,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*W,.74f*H,.40f*W,.07f*H,"Undo last change"));
    const float iy=r.settings_undo.valid?.82f*H:.74f*H;
    e.push_back(el(kKeyIdentityRefresh,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*W,iy,.20f*W,.07f*H,"Refresh ID"));
    e.push_back(el(kKeyIdentityTransfer,1,PXC_COMPONENT_BUTTON,kFocusable,.30f*W,iy,.20f*W,.07f*H,"Move device"));
    e.push_back(el(kKeyIdentityReceive,1,PXC_COMPONENT_BUTTON,kFocusable,.52f*W,iy,.20f*W,.07f*H,"Receive ID"));
    e.push_back(el(kKeyIdentitySignOut,1,PXC_COMPONENT_BUTTON,kFocusable,.74f*W,iy,.18f*W,.07f*H,"Sign out"));
    e.push_back(el(62,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*W,.91f*H,.84f*W,.06f*H,"Back to Home"));
}

// Applies one Settings item to the native state. Mode persists via the Java orientation path;
// high contrast goes through the Framework settings registry (contrast_setting).
plf_status apply_settings_item(R& r,size_t index){
    using namespace postlain::product;
    SettingsEntry entries[4]{};
    if(settings_entries(r.mode==ModePreference::Console?Mode::Console:Mode::Personal,entries)!=4u)return PLF_INTERNAL_ERROR;
    if(index>=4)return PLF_NOT_FOUND;
    SettingsState state{r.mode,r.a11y};
    state.prefs.high_contrast=r.high_contrast;
    apply_setting_with_undo(entries[index].id,state,r.settings_undo);
    r.mode=state.mode;
    r.a11y=state.prefs;
    r.a11y.high_contrast=false;
    if(entries[index].id==SettingId::HighContrast){
        const auto st=contrast_setting(r,state.prefs.high_contrast);
        if(st!=PLF_OK)return st;
    }
    r.haptic_pending=true;
    return scene(r);
}

postlain::product::ControllerAction st_intent(jint key){return postlain::product::map_controller_key(int32_t(key));}
// Shoulder and trigger intents for controller buttons. Returns PLF_NOT_FOUND when the key is not
// handled here so the Experience input path keeps it.
plf_status controller_intent(R& r,postlain::product::ControllerAction action){
    using namespace postlain::product;
    if(action==ControllerAction::None||action==ControllerAction::Menu)return PLF_NOT_FOUND;
    if(action==ControllerAction::Search){r.command=4;return PLF_OK;}
    pfn_snapshot route{};route.struct_size=sizeof(route);
    auto st=r.napi->snapshot(r.nav,&route);
    if(st!=PLF_OK)return st;
    if(action==ControllerAction::Back){
        if(route.current_route==1)return PLF_NOT_FOUND;
        st=r.napi->back(r.nav);
    }else{
        if(route.current_route!=2)return PLF_NOT_FOUND;
        const Layout l=current_layout(r);
        const auto count=r.search_query.empty()?r.lib.search(r.search_query).size():r.search.query(r.search_query,r.lib,r.mode==ModePreference::Console?Mode::Console:Mode::Personal).size();const Page pg=paginate(count,l.per_page(),r.page);
        if(action==ControllerAction::ShoulderLeft)r.page=pg.page>0?pg.page-1:0;
        else if(action==ControllerAction::ShoulderRight)r.page=std::min(pg.page+1,pg.pages-1);
        else if(action==ControllerAction::TriggerLeft)r.page=0;
        else r.page=pg.pages-1;
    }
    if(st!=PLF_OK)return st;
    return scene(r);
}

void space_elements(R& r,std::vector<pfu_element>& e,std::vector<std::string>& text,bool){
    const auto ids=r.workspace.documents(r.lib);
    text.reserve(text.size()+ids.size()+1);
    e.push_back(el(200,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.08f*float(r.w),.10f*float(r.h),.84f*float(r.w),52,"Workspace"));
    const size_t count=std::min<size_t>(ids.size(),6);
    for(size_t i=0;i<count;++i){
        const auto& item=r.lib.entries()[ids[i]];
        e.push_back(el_s(kKeySpaceBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*float(r.w),(.22f+.10f*float(i))*float(r.h),.84f*float(r.w),.075f*float(r.h),keep(text,ascii_label(item.title,label_chars(.84f*float(r.w))))));
    }
}
plf_status scene(R&r){if(!r.comp)return PLF_INVALID_STATE;if(!r.ui){r.uapi=pfu_get_api(PFU_ABI_MAJOR,PFU_ABI_MINOR);if(!r.uapi)return PLF_INCOMPATIBLE_SERVICE;auto s=r.uapi->create(r.comp,64,&r.ui);if(s!=PLF_OK)return s;}const bool console=r.mode==postlain::product::ModePreference::Console;const float W=float(r.w),H=float(r.h);pxc_visual_profile v{};v.struct_size=sizeof(v);v.background_rgba=postlain::product::kDeepBlack;v.contrast=r.high_contrast?1.28f:1.04f;v.saturation=1.0f;auto s=r.uapi->visual(r.ui,&v);if(s!=PLF_OK)return s;pxc_style st{};st.struct_size=sizeof(st);st.token_id=1;const auto grad=postlain::product::cinematic_gradient(0);st.color_start=r.startup_background.palette.size()>=2?r.startup_background.palette.front():grad.start;st.color_end=r.startup_background.palette.size()>=2?r.startup_background.palette.back():grad.end;st.gradient_angle=.38f;st.highlight=.18f;st.shadow=.30f;st.corner_radius=22;s=r.uapi->style(r.ui,&st);if(s!=PLF_OK)return s;
pxc_style startupText{};startupText.struct_size=sizeof(startupText);startupText.token_id=2;startupText.color_start=0xFFFFFFFFu;startupText.color_end=0xDDE7FFFFu;startupText.gradient_angle=0.f;startupText.highlight=.08f;startupText.shadow=.08f;startupText.corner_radius=0.f;
pxc_style startupPrimary{};startupPrimary.struct_size=sizeof(startupPrimary);startupPrimary.token_id=3;startupPrimary.color_start=0xFFFFFFFFu;startupPrimary.color_end=0xE8EEFFFFu;startupPrimary.gradient_angle=.2f;startupPrimary.highlight=.20f;startupPrimary.shadow=.18f;startupPrimary.corner_radius=999.f;
pxc_style startupQuiet{};startupQuiet.struct_size=sizeof(startupQuiet);startupQuiet.token_id=4;startupQuiet.color_start=0xFFFFFF22u;startupQuiet.color_end=0xFFFFFF08u;startupQuiet.gradient_angle=.2f;startupQuiet.highlight=.10f;startupQuiet.shadow=.10f;startupQuiet.corner_radius=999.f;
if(r.first){if((s=r.uapi->style(r.ui,&startupText))!=PLF_OK)return s;if((s=r.uapi->style(r.ui,&startupPrimary))!=PLF_OK)return s;if((s=r.uapi->style(r.ui,&startupQuiet))!=PLF_OK)return s;}
std::vector<pfu_element> e;std::vector<std::string> text;text.reserve(16);e.push_back(el(1,0,PXC_COMPONENT_CARD,PXC_VISIBLE,0,0,W,H,"POSTLAIN"));if(r.first){startup_elements(r,e,text,W,H);}else {pfn_snapshot route{};route.struct_size=sizeof(route);s=r.napi->snapshot(r.nav,&route);if(s!=PLF_OK)return s;if(route.current_route==2){library_elements(r,e,text);}else if(route.current_route==3){technology_elements(r,e,text);}else if(route.current_route==4){hub_elements(r,e,text);}else if(route.current_route==5){settings_elements(r,e,text);}else if(route.current_route==8){notification_elements(r,e,text);}else if(route.current_route==6){game_elements(r,e,text);}else if(route.current_route==7){space_elements(r,e,text,false);}else if(route.current_route!=1){const char* labels[]={"","","Universal Library","Technology Center","Universal Hub"};const char* states[]={"","","Choose a file using Android permissions","Adaptive render resolution is active","Open system controls with your permission"};auto id=route.current_route;if(id<2||id>4)return PLF_INVALID_STATE;e.push_back(el(60,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.08f*W,.12f*H,.84f*W,52,labels[id]));e.push_back(el(61,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.08f*W,.33f*H,.84f*W,55,states[id]));e.push_back(el(63,1,PXC_COMPONENT_BUTTON,PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE,.08f*W,.48f*H,.84f*W,.16f*H,id==2?"Choose file":id==3?(r.high_contrast?"High contrast: On":"High contrast: Off"):"Android settings"));e.push_back(el(62,1,PXC_COMPONENT_BUTTON,PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE,.08f*W,.70f*H,.84f*W,.16f*H,"Back to Home"));}else if(console){e.push_back(el(10,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.06f*H,.4f*W,52,"POSTLAIN"));e.push_back(el(11,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.14f*H,.75f*W,36,"HOME     LIBRARY     TECHNOLOGY"));e.push_back(el(kKeyMode,1,PXC_COMPONENT_BUTTON,kFocusable,.72f*W,.06f*H,.22f*W,.08f*H,"Switch to Personal"));e.push_back(el(kKeySettings,1,PXC_COMPONENT_BUTTON,kFocusable,.48f*W,.06f*H,.22f*W,.08f*H,"Settings"));const char*l[]={"Library","Technology Center","Universal Hub"};for(uint32_t i=0;i<3;i++)e.push_back(el(20+i,1,PXC_COMPONENT_CARD,PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE,.06f*W+i*.30f*W,.32f*H,.27f*W,.38f*H,l[i]));e.push_back(el(kKeyGameHub,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.74f*H,.40f*W,.08f*H,"Game Hub"));if(const auto* cont=r.lib.continue_entry()){text.reserve(1);e.push_back(el_s(kKeyContinue,1,PXC_COMPONENT_BUTTON,kFocusable,.48f*W,.74f*H,.46f*W,.08f*H,keep(text,ascii_label("Continue: "+cont->title,label_chars(.46f*W)))));}else e.push_back(el(30,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,.86f*H,.85f*W,32,"Select a destination"));}else{e.push_back(el(40,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.08f*W,.06f*H,.84f*W,52,"POSTLAIN"));e.push_back(el(41,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.08f*W,.15f*H,.84f*W,34,"Personal Mode"));e.push_back(el(kKeyMode,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*W,.84f*H,.84f*W,.06f*H,"Switch to Console"));const char*l[]={"Library","Game Hub","Workspace","Technology","Universal Hub","Settings"};const uint64_t keys[]={50,kKeyGameHub,kKeyWorkspace,51,52,kKeySettingsList};for(uint32_t i=0;i<6;i++)e.push_back(el(keys[i],1,PXC_COMPONENT_BUTTON,PXC_VISIBLE|PXC_FOCUSABLE|PXC_ACCESSIBLE,.08f*W,.20f*H+i*.085f*H,.84f*W,.065f*H,l[i]));if(const auto* cont=r.lib.continue_entry()){text.reserve(1);e.push_back(el_s(kKeyContinue,1,PXC_COMPONENT_BUTTON,kFocusable,.08f*W,.74f*H,.84f*W,.08f*H,keep(text,ascii_label("Continue: "+cont->title,label_chars(.84f*W)))));}}}if(!r.first){pfn_snapshot tip_route{};tip_route.struct_size=sizeof(tip_route);
        if(r.napi->snapshot(r.nav,&tip_route)==PLF_OK&&tip_route.current_route==1){
            r.shown_tip=postlain::product::next_tip(postlain::product::TipContext::Home,r.tip_seen);
            if(r.shown_tip!=postlain::product::Tip::None)
                e.push_back(el_s(72,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.06f*W,console?.95f*H:.92f*H,.88f*W,console?.04f*H:.06f*H,keep(text,postlain::product::tip_text(r.shown_tip))));
        }else r.shown_tip=postlain::product::Tip::None;
    }
    const auto* startup_state=r.first?postlain::product::find_presentation_state(r.startup_states,r.startup_machine.state()):nullptr;
    if(startup_state){for(const auto& d:startup_state->elements){if(d.kind!=postlain::product::PresentationElementKind::Image)continue;const auto* image=r.resources.resolve_image(d.resource);if(!image)continue;uint64_t texture_id=0;bool upload=false;s=r.textures.bind(d.resource,image->revision,texture_id,upload);if(s!=PLF_OK)return s;if(upload){pxc_texture tex{};tex.struct_size=sizeof(tex);tex.id=texture_id;tex.width=image->width;tex.height=image->height;tex.stride_bytes=image->width*4u;tex.rgba8=image->rgba8.data();s=r.uapi->texture(r.ui,&tex);if(s!=PLF_OK)return s;}}}
    s=r.uapi->reconcile(r.ui,e.data(),uint32_t(e.size()));
    if(s==PLF_OK&&startup_state){for(const auto& d:startup_state->elements){if(d.kind!=postlain::product::PresentationElementKind::Image)continue;const auto* image=r.resources.resolve_image(d.resource);if(!image)continue;uint64_t texture_id=0;bool upload=false;s=r.textures.bind(d.resource,image->revision,texture_id,upload);if(s!=PLF_OK)break;pfu_material m{};m.struct_size=sizeof(m);m.key=d.key;m.texture_id=texture_id;m.rgba=0xffffffffu;m.opacity=1.f;m.corner_radius=0.f;s=r.uapi->material(r.ui,&m);if(s!=PLF_OK)break;}}
    if(s==PLF_OK&&startup_state){
        const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
        if(!api)return PLF_INCOMPATIBLE_SERVICE;
        const bool entering=startup_state->id!=r.startup_scene_state;
        const bool exiting=r.startup_machine.transitioning_out();
        const bool begin_exit=exiting&&!r.startup_scene_exiting;
        const uint32_t policy_duration=postlain::product::motion_duration_ms(
            postlain::product::MotionKind::Transition,r.a11y)==0?0:startup_state->transition_ms;
        for(const auto& d:startup_state->elements){
            uint64_t node_id=0;
            if(r.uapi->node_for_key(r.ui,d.key,&node_id)!=PLF_OK)continue;
            pxc_node node{};node.struct_size=sizeof(node);
            s=api->node_get(r.comp,node_id,&node);if(s!=PLF_OK)break;
            node.scale=d.scale;node.corner_radius=d.corner_radius;
            if(entering)node.opacity=
                startup_state->transition_in=="fade"&&policy_duration>0?0.f:d.opacity;
            s=api->node_upsert(r.comp,&node);if(s!=PLF_OK)break;
            if(entering&&startup_state->transition_in=="fade"&&policy_duration>0){
                pxc_motion motion{};motion.struct_size=sizeof(motion);motion.node=node_id;
                motion.property=PXC_PROPERTY_OPACITY;motion.easing=PXC_EASE_CUBIC;
                motion.start_ns=r.current_frame_ns;
                motion.duration_ns=uint64_t(policy_duration)*1000000ull;
                motion.destination=d.opacity;
                s=api->motion_start(r.comp,&motion);if(s!=PLF_OK)break;
            }else if(begin_exit&&startup_state->transition_out=="fade"&&policy_duration>0){
                pxc_motion motion{};motion.struct_size=sizeof(motion);motion.node=node_id;
                motion.property=PXC_PROPERTY_OPACITY;motion.easing=PXC_EASE_CUBIC;
                motion.start_ns=r.current_frame_ns;
                motion.duration_ns=uint64_t(policy_duration)*1000000ull;
                motion.destination=0.f;
                s=api->motion_start(r.comp,&motion);if(s!=PLF_OK)break;
            }
        }
    }
    r.scene=s==PLF_OK;if(s==PLF_OK){if(startup_state){r.startup_scene_state=startup_state->id;r.startup_scene_exiting=r.startup_machine.transitioning_out();}uint64_t n=0;pfn_snapshot route{};route.struct_size=sizeof(route);(void)r.napi->snapshot(r.nav,&route);uint64_t k=0;if(r.first&&startup_state){for(const auto& d:startup_state->elements)if(d.kind==postlain::product::PresentationElementKind::Button){k=d.key;break;}}else k=route.current_route==2?kKeyAdd:route.current_route==5?kKeySettingBase:route.current_route!=1?62:(console?20:50);if(k!=0&&r.uapi->node_for_key(r.ui,k,&n)==PLF_OK){const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);(void)api->focus_set(r.comp,n);const uint32_t duration=postlain::product::motion_duration_ms(postlain::product::MotionKind::Focus,r.a11y);pxc_node node{};node.struct_size=sizeof(node);if(api->node_get(r.comp,n,&node)==PLF_OK){if(duration==0){if(node.opacity!=1.f){node.opacity=1.f;(void)api->node_upsert(r.comp,&node);}}else{node.opacity=.72f;if(api->node_upsert(r.comp,&node)==PLF_OK){pxc_motion motion{};motion.struct_size=sizeof(motion);motion.node=n;motion.property=PXC_PROPERTY_OPACITY;motion.easing=PXC_EASE_CUBIC;motion.duration_ns=uint64_t(duration)*1000000ull;motion.destination=1.f;(void)api->motion_start(r.comp,&motion);}}}}}return s;}
plf_status kill(R*r){if(!r)return PLF_OK;
 if(r->module_runtime_ready){
  std::vector<std::string> ids;for(const auto&m:r->modules.modules())ids.push_back(m.id);
  for(const auto&id:ids){
   for(const auto&m:r->modules.modules())if(m.id==id&&(m.state==postlain::product::ModuleState::Active||m.state==postlain::product::ModuleState::Suspended))(void)r->module_runtime.stop(id,50);
   (void)r->module_runtime.unregister_downloaded(id);
  }
  const auto ms=r->module_runtime.shutdown();if(ms!=PLF_OK)return ms;r->module_runtime_ready=false;
 }if(r->window){const auto status=r->host.surface_destroyed();if(status!=PLF_OK)return status;ANativeWindow_release(r->window);r->window=nullptr;}if(r->ui&&r->uapi){const auto status=r->uapi->destroy_checked(&r->ui);if(status!=PLF_OK)return status;}if(r->settings){const auto ss=r->sapi->destroy_checked(&r->settings);if(ss!=PLF_OK)return ss;}if(r->nav){const auto ns=r->napi->destroy_checked(&r->nav);if(ns!=PLF_OK)return ns;}const auto status=r->host.shutdown(100);if(status!=PLF_OK)return status;delete r;return PLF_OK;}
}
static jlong native_create_impl(
    JNIEnv* env,jint w,jint h,jboolean contrast,jstring saved,jstring startupModule,jintArray report){
    auto write=[&](int stage,plf_status status){
        __android_log_print(ANDROID_LOG_ERROR,"POSTLAIN-STARTUP","stage=%d status=%u",
                            stage,static_cast<unsigned>(status));
        if(report&&env->GetArrayLength(report)>=2){
            jint fields[2]={stage,static_cast<jint>(status)};
            env->SetIntArrayRegion(report,0,2,fields);
        }
    };
    if(w<1||h<1||w>8192||h>8192){write(1,PLF_INVALID_ARGUMENT);return 0;}
    auto* r=new(std::nothrow)R();
    if(!r){write(1,PLF_OUT_OF_MEMORY);return 0;}
    r->w=uint32_t(w);r->h=uint32_t(h);
    // Startup modules are declarative. Parse the bounded contract before presenting module data.
    if(startupModule){
        const char* raw=env->GetStringUTFChars(startupModule,nullptr);
        if(raw){
            r->startup_module.assign(raw);
            env->ReleaseStringUTFChars(startupModule,raw);
            postlain::product::PresentationManifest manifest;
            r->startup_module_valid=
                postlain::product::parse_presentation_manifest(r->startup_module,manifest)==PLF_OK;
            if(r->startup_module_valid){
                std::vector<postlain::product::ExperienceState> states;
                states.reserve(manifest.states.size());
                for(const auto& item:manifest.states){
                    auto gate=postlain::product::StateGate::None;
                    if(item.gate=="timer"){
                        if(item.duration_ns==0){r->startup_module_valid=false;break;}
                    }else if(item.gate=="host.identity.verified"){
                        gate=postlain::product::StateGate::IdentityVerified;
                    }else if(item.gate=="host.navigation.enter_and_ready"){
                        gate=postlain::product::StateGate::EnterAndReady;
                    }else{
                        r->startup_module_valid=false;break;
                    }
                    const uint64_t transition_out_ns=item.transition_out=="fade"?
                        uint64_t(item.transition_ms)*1000000ull:0;
                    states.push_back({item.id,item.duration_ns,gate,item.first_run_only,
                                      transition_out_ns});
                }
                if(r->startup_module_valid){
                    r->startup_states=std::move(manifest.states);
                    r->startup_background=std::move(manifest.background);
                    constexpr double pi=3.14159265358979323846;
                    for(uint32_t x=0;x<r->w;++x){
                        const double angle=2.0*pi*r->startup_background.wave_cycles_x*
                                           static_cast<double>(x)/
                                           static_cast<double>(r->w);
                        r->wave_x_sin[x]=static_cast<float>(std::sin(angle));
                        r->wave_x_cos[x]=static_cast<float>(std::cos(angle));
                    }
                    r->startup_machine_ready=
                        r->startup_machine.configure(std::move(states))==PLF_OK;
                    r->startup_module_valid=r->startup_machine_ready;
                }
            }
        }
    }
    if(!r->startup_module_valid||!r->startup_machine_ready){
        write(1,PLF_INVALID_ARGUMENT);
        delete r;
        return 0;
    }
    // Identity gate: only IdentityGate authentication clears onboarding; the caller cannot skip it.
    r->first=true;
    if(saved){
        const char* chars=env->GetStringUTFChars(saved,nullptr);
        if(chars){
            if(r->lib.deserialize(chars)!=PLF_OK){
                r->lib_rejected=true;
                (void)g_recovery.report(postlain::product::Component::Library,PLF_INVALID_ARGUMENT);
                __android_log_print(ANDROID_LOG_WARN,"POSTLAIN-STARTUP","stored library rejected; starting empty");
            }
            env->ReleaseStringUTFChars(saved,chars);
        }
    }
    r->adapter.struct_size=sizeof(r->adapter);
    auto status=plp_android_state_initialize(&r->as);
    if(status!=PLF_OK){write(2,status);kill(r);return 0;}
    status=plp_android_adapter_make(&r->as,&r->adapter);
    if(status!=PLF_OK){write(3,status);kill(r);return 0;}
    r->gate.begin(0);
    status=r->host.bootstrap(r->adapter);
    if(status!=PLF_OK){write(4,status);kill(r);return 0;}
    r->gate.mark(postlain::product::Critical::Bootstrap);
    status=r->module_runtime.initialize(r->host.context(),r->modules,r->host.services().modules());
    if(status!=PLF_OK){write(4,status);kill(r);return 0;}
    r->module_runtime_ready=true;
    pfa_experience_config c{};
    c.struct_size=sizeof(c);c.event_capacity=128;
    c.width=r->w;c.height=r->h;
    c.max_nodes=128;c.max_motions=64;c.max_voices=8;
    c.sample_rate=48000;c.frame_budget_ns=16666667ull;
    c.memory_budget_bytes=64ull*1024ull*1024ull;
    status=r->host.create_experience(c);
    if(status!=PLF_OK){write(5,status);kill(r);return 0;}
    status=r->host.experience().borrow_composition(r->comp);
    if(status!=PLF_OK){write(6,status);kill(r);return 0;}
    r->gate.mark(postlain::product::Critical::Experience);
    status=initialize_settings(*r,contrast==JNI_TRUE);
    if(status==PLF_OK)r->gate.mark(postlain::product::Critical::Settings);
    if(status==PLF_OK)status=initialize_navigation(*r);
    if(status==PLF_OK)r->gate.mark(postlain::product::Critical::Navigation);
    if(status==PLF_OK)status=scene(*r);
    if(status==PLF_OK)r->gate.mark(postlain::product::Critical::Scene);
    if(status!=PLF_OK){write(7,status);kill(r);return 0;}
    if(report&&env->GetArrayLength(report)>=2){
        jint fields[2]={0,0};env->SetIntArrayRegion(report,0,2,fields);
    }
    return reinterpret_cast<jlong>(r);
}
extern "C" JNIEXPORT jlong JNICALL Java_com_postlain_launcher_PostlainActivity_nativeCreate(
    JNIEnv* env,jobject,jint w,jint h,jboolean,jboolean contrast,jstring saved,jstring startupModule,jintArray report){
    try{
        return native_create_impl(env,w,h,contrast,saved,startupModule,report);
    }catch(const std::bad_alloc&){
        __android_log_print(ANDROID_LOG_ERROR,"POSTLAIN-STARTUP","nativeCreate bad_alloc");
        return 0;
    }catch(const std::exception& ex){
        __android_log_print(ANDROID_LOG_ERROR,"POSTLAIN-STARTUP","nativeCreate exception: %s",ex.what());
        return 0;
    }catch(...){
        __android_log_print(ANDROID_LOG_ERROR,"POSTLAIN-STARTUP","nativeCreate unknown exception");
        return 0;
    }
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeUnicodeFont(JNIEnv* env,jobject,jlong h,jintArray codepoints,jbyteArray glyphs,jint gw,jint gh,jint columns){
    auto* r=reinterpret_cast<R*>(h);if(!r||!r->comp||!codepoints||!glyphs||gw<=0||gh<=0||columns<=0)return PLF_INVALID_ARGUMENT;
    const jsize count=env->GetArrayLength(codepoints);if(count<=0||count>256)return PLF_INVALID_ARGUMENT;
    const uint64_t rows=(static_cast<uint64_t>(count)+static_cast<uint32_t>(columns)-1u)/static_cast<uint32_t>(columns);
    const uint64_t expected=static_cast<uint64_t>(columns)*static_cast<uint32_t>(gw)*rows*static_cast<uint32_t>(gh);
    if(expected>INT32_MAX||env->GetArrayLength(glyphs)!=static_cast<jsize>(expected))return PLF_INVALID_ARGUMENT;
    std::vector<jint> cps(static_cast<size_t>(count));env->GetIntArrayRegion(codepoints,0,count,cps.data());if(env->ExceptionCheck())return PLF_INTERNAL_ERROR;
    std::vector<uint32_t> native_cps(static_cast<size_t>(count));for(jsize i=0;i<count;++i)native_cps[static_cast<size_t>(i)]=static_cast<uint32_t>(cps[static_cast<size_t>(i)]);
    std::vector<jbyte> alpha(static_cast<size_t>(expected));env->GetByteArrayRegion(glyphs,0,static_cast<jsize>(expected),alpha.data());if(env->ExceptionCheck())return PLF_INTERNAL_ERROR;
    pxc_glyph_atlas atlas{};atlas.struct_size=sizeof(atlas);atlas.glyph_width=static_cast<uint32_t>(gw);atlas.glyph_height=static_cast<uint32_t>(gh);atlas.columns=static_cast<uint32_t>(columns);atlas.glyph_count=static_cast<uint32_t>(count);atlas.stride_bytes=static_cast<uint32_t>(columns*gw);atlas.codepoints=native_cps.data();atlas.alpha8=reinterpret_cast<const uint8_t*>(alpha.data());
    const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);return api&&api->glyph_atlas_set?api->glyph_atlas_set(r->comp,&atlas):PLF_INCOMPATIBLE_SERVICE;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeSurface(JNIEnv* env,jobject,jlong h,jobject surf,jint w,jint he,jlong gen){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!surf||r->window)return PLF_INVALID_STATE;
    ANativeWindow* win=ANativeWindow_fromSurface(env,surf);
    if(!win)return PLF_NOT_FOUND;
    // The Android Surface is owned by the Product composition presenter.
    if(ANativeWindow_setBuffersGeometry(win,static_cast<int32_t>(r->w),
                                       static_cast<int32_t>(r->h),WINDOW_FORMAT_RGBA_8888)!=0){
        ANativeWindow_release(win);return PLF_INVALID_STATE;
    }
    ple_surface lease{};lease.struct_size=sizeof(lease);
    lease.native_surface=win;
    lease.width=uint32_t(std::max(1,w));lease.height=uint32_t(std::max(1,he));
    lease.generation=uint64_t(gen);
    const auto status=r->host.surface_created(lease);
    if(status!=PLF_OK){if(r->host.experience().attached())r->window=win;else ANativeWindow_release(win);return status;}
    r->window=win; // retain until detach has completed
    r->gate.mark(postlain::product::Critical::Surface);
    return PLF_OK;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeSurfaceLost(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r)return PLF_INVALID_ARGUMENT;
    if(!r->window)return PLF_OK;
    const auto status=r->host.surface_destroyed();
    if(status==PLF_OK){ANativeWindow_release(r->window);r->window=nullptr;r->gate.clear(postlain::product::Critical::Surface);}
    return status;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeFrame(JNIEnv*,jobject,jlong h,jlong now){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||now<0||!r->scene||!r->window||!r->gate.ready())return PLF_INVALID_STATE;
    r->current_frame_ns=static_cast<uint64_t>(now);
    if(!r->startup_started){if(!r->startup_machine_ready)return PLF_INVALID_STATE;r->startup_machine.begin(uint64_t(now),r->identity.authenticated());r->startup_started=true;}
    const std::string boot_before(r->startup_machine.state());
    const bool boot_changed=r->startup_machine.update(uint64_t(now),true);
    if(r->startup_machine.complete()&&r->identity.authenticated())r->first=false;
    if(boot_changed||boot_before!=r->startup_machine.state()){const auto st=scene(*r);if(st!=PLF_OK)return st;}
    pxc_frame f{};
    const auto status=r->host.experience().render(uint64_t(now),f);
    if(status!=PLF_OK)return status;
    if(!f.rgba8 || f.width!=r->w || f.height!=r->h ||
       f.stride_bytes<uint64_t(f.width)*4u)return PLF_INVALID_STATE;
    // Reject a blank frame before posting it. A successful API return is not a visual qualification.
    bool visible=false;
    const uint8_t* firstPixel=f.rgba8;
    for(uint32_t y=0;y<f.height && !visible;++y){
        const uint8_t* row=f.rgba8+size_t(y)*f.stride_bytes;
        for(uint32_t x=0;x<f.width;++x){
            const uint8_t* p=row+size_t(x)*4u;
            if(p[0]!=firstPixel[0]||p[1]!=firstPixel[1]||p[2]!=firstPixel[2]){
                visible=true;break;
            }
        }
    }
    if(!visible){
        __android_log_print(ANDROID_LOG_ERROR,"POSTLAIN-STARTUP",
                            "first frame has no visible pixel variation: %ux%u",f.width,f.height);
        return PLF_INVALID_STATE;
    }
    ANativeWindow_Buffer buffer{};
    if(ANativeWindow_lock(r->window,&buffer,nullptr)!=0)return PLF_INVALID_STATE;
    const bool valid=buffer.bits&&buffer.format==WINDOW_FORMAT_RGBA_8888 &&
                     buffer.width==static_cast<int32_t>(f.width) &&
                     buffer.height==static_cast<int32_t>(f.height) &&
                     buffer.stride>=static_cast<int32_t>(f.width);
    if(!valid){
        __android_log_print(ANDROID_LOG_ERROR,"POSTLAIN-STARTUP",
                            "surface buffer mismatch: format=%d size=%dx%d stride=%d expected=%ux%u",
                            buffer.format,buffer.width,buffer.height,buffer.stride,f.width,f.height);
        (void)ANativeWindow_unlockAndPost(r->window);
        return PLF_INVALID_STATE;
    }
    auto* dst=static_cast<uint8_t*>(buffer.bits);
    const size_t pitch=size_t(buffer.stride)*4u;
    for(uint32_t y=0;y<f.height;++y)
        std::memcpy(dst+size_t(y)*pitch,
                    f.rgba8+size_t(y)*f.stride_bytes,size_t(f.width)*4u);
    if(r->startup_started)
        apply_startup_wave(*r,dst,f.width,f.height,pitch,static_cast<uint64_t>(now));
    const int posted=ANativeWindow_unlockAndPost(r->window);
    return posted==0?static_cast<jint>(PLF_OK):static_cast<jint>(PLF_INVALID_STATE);
}
namespace {
bool is_node(R& r,uint64_t key,uint64_t node){uint64_t n=0;return r.uapi->node_for_key(r.ui,key,&n)==PLF_OK&&n==node;}
bool open_entry(R& r,const postlain::product::LibraryEntry& entry){
    r.open_uri=entry.uri;r.command=3;
    if(r.lib.mark_opened(entry.uri)==PLF_OK)r.lib_dirty=true;
    return true;
}
// Returns PLF_NOT_FOUND when the node does not belong to the Library/Continue controls.
plf_status handle_library_action(R& r,uint64_t node){
    using namespace postlain::product;
    pfn_snapshot route{};route.struct_size=sizeof(route);
    auto st=r.napi->snapshot(r.nav,&route);if(st!=PLF_OK)return st;
    if(route.current_route==1&&is_node(r,kKeyContinue,node)){
        const auto* cont=r.lib.continue_entry();
        if(!cont)return PLF_NOT_FOUND;
        open_entry(r,*cont);return scene(r);
    }
    if(route.current_route!=2)return PLF_NOT_FOUND;
        const Layout l=current_layout(r);
    const auto order=r.lib.search(r.search_query);
    const Page pg=paginate(order.size(),l.per_page(),r.page);
    for(size_t i=0;i<pg.count;++i){
        const bool open=is_node(r,kKeyOpen+i,node);
        if(!open&&!is_node(r,kKeyRemove+i,node))continue;
        const LibraryEntry entry=r.lib.entries()[order[pg.first+i]];
        if(open){open_entry(r,entry);return scene(r);}
        st=r.lib.remove(entry.uri);if(st!=PLF_OK)return st;
        r.lib_dirty=true;return scene(r);
    }
    return PLF_NOT_FOUND;
}
plf_status activate_search_result(R& r,uint64_t node){
    using namespace postlain::product;
    if(r.search_query.empty())return PLF_NOT_FOUND;
    const Layout l=current_layout(r);
    const auto results=r.search.query(r.search_query,r.lib,r.mode==ModePreference::Console?Mode::Console:Mode::Personal);
    const Page pg=paginate(results.size(),l.per_page(),r.page);
    for(size_t i=0;i<pg.count;++i){
        if(!is_node(r,kKeySearchResultBase+i,node))continue;
        const auto& result=results[pg.first+i];
        if(result.kind==SearchKind::Content){
            if(result.index>=r.lib.entries().size())return PLF_NOT_FOUND;
            open_entry(r,r.lib.entries()[result.index]);return scene(r);
        }
        r.search_query.clear();r.page=0;
        if(result.kind==SearchKind::Setting){
            r.settings_focus=result.index;auto st=r.napi->push(r.nav,5);if(st!=PLF_OK)return st;return scene(r);
        }
        const uint64_t routes[]={1,2,3,4,5};
        if(result.index>=5)return PLF_NOT_FOUND;
        auto st=r.napi->enter_root(r.nav,1);if(st!=PLF_OK)return st;
        if(routes[result.index]!=1){st=r.napi->push(r.nav,routes[result.index]);if(st!=PLF_OK)return st;}
        return scene(r);
    }
    return PLF_NOT_FOUND;
}
plf_status drain_activation(R* r){
    if(!r||!r->comp)return PLF_INVALID_STATE;
    const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
    pxc_action event{};
    event.struct_size=sizeof(event);
    for(unsigned i=0;i<64;++i){
        const auto result=api->action_poll(r->comp,&event);
        if(result==PLF_NOT_FOUND)return PLF_OK;
        if(result!=PLF_OK)return result;
        if(!r->first&&event.kind==PXC_ACTION_ACTIVATE){
            r->haptic_pending=true;
            if(r->shown_tip!=postlain::product::Tip::None)r->tip_seen=postlain::product::mark_seen(r->tip_seen,r->shown_tip);
            uint64_t undo_node=0;
            if(r->settings_undo.valid&&r->uapi->node_for_key(r->ui,kKeyUndo,&undo_node)==PLF_OK&&undo_node==event.node){
                postlain::product::SettingsState state{r->mode,r->a11y};state.prefs.high_contrast=r->high_contrast;
                if(!postlain::product::undo_setting(state,r->settings_undo))return PLF_NOT_FOUND;
                const bool contrast_changed=state.prefs.high_contrast!=r->high_contrast;
                r->mode=state.mode;r->a11y=state.prefs;r->a11y.high_contrast=false;
                if(contrast_changed){const auto st=contrast_setting(*r,state.prefs.high_contrast);if(st!=PLF_OK)return st;}
                r->haptic_pending=true;return scene(*r);
            }
            for(uint64_t i=0;i<4;++i){
                uint64_t item_node=0;
                if(r->uapi->node_for_key(r->ui,kKeySettingBase+i,&item_node)==PLF_OK&&item_node==event.node)
                    return apply_settings_item(*r,size_t(i));
            }
            for(uint64_t key:{kKeySettings,kKeySettingsList}){
                uint64_t open_node=0;
                if(r->uapi->node_for_key(r->ui,key,&open_node)==PLF_OK&&open_node==event.node){
                    const auto st=r->napi->push(r->nav,5);
                    if(st!=PLF_OK)return st;
                    return scene(*r);
                }
            }
            for(const auto& pair:{std::pair<uint64_t,uint64_t>{kKeyWorkspace,7}}){
                uint64_t node=0;if(r->uapi->node_for_key(r->ui,pair.first,&node)==PLF_OK&&node==event.node){
                    const auto st=r->napi->push(r->nav,pair.second);return st==PLF_OK?scene(*r):st;
                }
            }
            pfn_snapshot active_route{};active_route.struct_size=sizeof(active_route);
            if(r->napi->snapshot(r->nav,&active_route)==PLF_OK&&active_route.current_route==7){
                std::vector<size_t> ids;
                ids=r->workspace.documents(r->lib);
                for(size_t si=0;si<std::min<size_t>(ids.size(),6);++si){uint64_t node=0;if(r->uapi->node_for_key(r->ui,kKeySpaceBase+si,&node)==PLF_OK&&node==event.node){open_entry(*r,r->lib.entries()[ids[si]]);return scene(*r);}}
            }
            uint64_t overlay_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyOverlay,&overlay_node)==PLF_OK&&overlay_node==event.node){
                postlain::product::GamingOverlayPolicy policy{};policy.os_overlay_capability=r->overlay_capability;policy.protected_content=false;
                if(policy.availability()!=postlain::product::OverlayAvailability::Available)return PLF_INVALID_STATE;
                r->command=6;return PLF_OK;
            }
            pfn_snapshot hub_route{};hub_route.struct_size=sizeof(hub_route);
            if(r->napi->snapshot(r->nav,&hub_route)==PLF_OK&&hub_route.current_route==4){
                postlain::product::HubContext hc{};hc.console=r->mode==postlain::product::ModePreference::Console;hc.notifications=r->notification_capability;hc.library_writable=true;hc.technology=true;
                const auto actions=postlain::product::hub_actions(hc);
                for(size_t hi=0;hi<actions.size();++hi){uint64_t n=0;if(r->uapi->node_for_key(r->ui,kKeyHubBase+hi,&n)!=PLF_OK||n!=event.node)continue;
                    switch(actions[hi]){
                    case postlain::product::HubAction::Settings:{auto st=r->napi->push(r->nav,5);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::Search:r->command=4;return PLF_OK;
                    case postlain::product::HubAction::Notifications:{auto st=r->napi->push(r->nav,9);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::Technology:{auto st=r->napi->push(r->nav,3);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::ModeSwitch:r->mode=r->mode==postlain::product::ModePreference::Console?postlain::product::ModePreference::Personal:postlain::product::ModePreference::Console;return scene(*r);
                    case postlain::product::HubAction::AddLibrary:r->command=1;return PLF_OK;
                    }
                }
            }
            uint64_t notifications_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyNotifications,&notifications_node)==PLF_OK&&notifications_node==event.node){auto st=r->napi->push(r->nav,9);return st==PLF_OK?scene(*r):st;}
            pfn_snapshot notice_route{};notice_route.struct_size=sizeof(notice_route);
            if(r->napi->snapshot(r->nav,&notice_route)==PLF_OK&&notice_route.current_route==9){
                const auto&items=r->notices.items();const size_t nc=std::min<size_t>(items.size(),6);
                for(size_t ni=0;ni<nc;++ni){uint64_t n=0;if(r->uapi->node_for_key(r->ui,kKeyNoticeBase+ni,&n)==PLF_OK&&n==event.node){r->notices.mark_read(items[items.size()-1-ni].id);return scene(*r);}}
            }
            uint64_t game_hub_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyGameHub,&game_hub_node)==PLF_OK&&game_hub_node==event.node){
                const auto st=r->napi->push(r->nav,6);return st==PLF_OK?scene(*r):st;
            }
            uint64_t quick_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyQuickPlay,&quick_node)==PLF_OK&&quick_node==event.node){
                const auto q=r->games.quick_play(r->lib,r->installed);if(q.installed){r->launch_package=q.installed->package_name;const auto opened=r->installed.mark_opened(q.installed->package_name);if(opened!=PLF_OK)return opened;r->command=7;return PLF_OK;}if(!q.content)return PLF_NOT_FOUND;open_entry(*r,*q.content);return scene(*r);
            }
            const auto game_ids=r->games.games(r->lib);size_t grow=0;
            for(const auto&app:r->installed.entries()){if(grow==5)break;uint64_t game_node=0;if(r->uapi->node_for_key(r->ui,kKeyGameBase+grow,&game_node)==PLF_OK&&game_node==event.node){r->launch_package=app.package_name;const auto opened=r->installed.mark_opened(app.package_name);if(opened!=PLF_OK)return opened;r->command=7;return PLF_OK;}++grow;}
            for(size_t gi=0;gi<game_ids.size()&&grow<5;++gi,++grow){uint64_t game_node=0;if(r->uapi->node_for_key(r->ui,kKeyGameBase+grow,&game_node)==PLF_OK&&game_node==event.node){open_entry(*r,r->lib.entries()[game_ids[gi]]);return scene(*r);}}
            uint64_t mode_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyMode,&mode_node)==PLF_OK&&mode_node==event.node){
                r->mode=r->mode==postlain::product::ModePreference::Console?postlain::product::ModePreference::Personal:postlain::product::ModePreference::Console;
                return scene(*r);
            }
            uint64_t more_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyMore,&more_node)==PLF_OK&&more_node==event.node){
                if(r->search_query.empty()){r->command=4;return PLF_OK;}
                r->search_query.clear();r->page=0;return scene(*r);
            }
            pfn_snapshot identity_route{};identity_route.struct_size=sizeof(identity_route);
            if(r->napi->snapshot(r->nav,&identity_route)==PLF_OK&&identity_route.current_route==5){
                uint64_t n=0;
                if(r->uapi->node_for_key(r->ui,kKeyIdentityRefresh,&n)==PLF_OK&&n==event.node){r->command=9;return PLF_OK;}
                if(r->uapi->node_for_key(r->ui,kKeyIdentityTransfer,&n)==PLF_OK&&n==event.node){r->command=10;return PLF_OK;}
                if(r->uapi->node_for_key(r->ui,kKeyIdentityReceive,&n)==PLF_OK&&n==event.node){r->command=11;return PLF_OK;}
                if(r->uapi->node_for_key(r->ui,kKeyIdentitySignOut,&n)==PLF_OK&&n==event.node){r->command=12;return PLF_OK;}
            }
            const auto search_status=activate_search_result(*r,event.node);
            if(search_status!=PLF_NOT_FOUND)return search_status;
            const auto lib_status=handle_library_action(*r,event.node);
            if(lib_status!=PLF_NOT_FOUND)return lib_status;
            uint64_t action_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyAdd,&action_node)==PLF_OK&&action_node==event.node){
                pfn_snapshot route{};route.struct_size=sizeof(route);
                auto st=r->napi->snapshot(r->nav,&route);if(st!=PLF_OK)return st;
                if(route.current_route==2){
                    if(action_node==event.node){r->command=1;return PLF_OK;}
                }
                if(route.current_route==4){r->command=2;return PLF_OK;}
                if(route.current_route==3){st=contrast_setting(*r,!r->high_contrast);return st==PLF_OK?scene(*r):st;}
            }
            const uint64_t keys[]={20,21,22,50,51,52,62};
            for(unsigned k=0;k<7;++k){uint64_t node=0;if(r->uapi->node_for_key(r->ui,keys[k],&node)!=PLF_OK||node!=event.node)continue;
                auto st=k==6?r->napi->back(r->nav):r->napi->push(r->nav,2+k%3);
                if(st!=PLF_OK)return st;
                return scene(*r);
            }
        }
        if(r->first&&event.kind==PXC_ACTION_ACTIVATE){
            const auto* state=postlain::product::find_presentation_state(r->startup_states,r->startup_machine.state());
            if(state)for(const auto& d:state->elements){
                if(d.kind!=postlain::product::PresentationElementKind::Button||d.action.empty())continue;
                uint64_t node=0;if(!r->uapi||!r->ui||r->uapi->node_for_key(r->ui,d.key,&node)!=PLF_OK||event.node!=node)continue;
                r->haptic_pending=true;
                const auto action=postlain::product::host_action_from_name(d.action);if(static_cast<uint16_t>(action)==0)return PLF_NOT_FOUND;
                const auto capability=postlain::product::host_action_capability(action);if(!postlain::product::HostCapabilityManifest::supports(capability))return PLF_INCOMPATIBLE_SERVICE;
                if(action==postlain::product::HostAction::NavigationEnter){r->startup_machine.request_enter();return PLF_OK;}
                r->pending_host_action=action;r->pending_host_payload=d.payload;
                if(action==postlain::product::HostAction::IdentityGoogleSignIn)r->identity_attempted=true;
                return PLF_OK;
            }
        }
    }
    return PLF_QUEUE_FULL;
}
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeKey(JNIEnv*,jobject,jlong h,jint key,jint action,jlong now){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp)return PLF_INVALID_ARGUMENT;
    const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
    pxc_input input{};
    input.struct_size=sizeof(input);
    input.kind=PLE_EVENT_KEY;input.code=uint32_t(key);
    input.action=action==0?PXC_INPUT_DOWN:PXC_INPUT_UP;
    input.timestamp_ns=uint64_t(now);
    if(action==0)r->startup_machine.request_enter();
    if(action==0){
        const auto intent=st_intent(key);
        const auto intent_status=controller_intent(*r,intent);
        if(intent_status==PLF_OK)return drain_activation(r);
        if(intent_status!=PLF_NOT_FOUND)return intent_status;
    }
    const auto status=api->input(r->comp,&input);
    if(status!=PLF_OK&&status!=PLF_NOT_FOUND)return status;
    return drain_activation(r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTouch(JNIEnv*,jobject,jlong h,jint action,jfloat x,jfloat y,jlong now){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp||action<0||action>2)return PLF_INVALID_ARGUMENT;
    if(action==0)r->startup_machine.request_enter();
    const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
    pxc_input input{};
    input.struct_size=sizeof(input);
    input.kind=PLE_EVENT_POINTER;
    input.action=action==0?PXC_INPUT_DOWN:action==1?PXC_INPUT_UP:PXC_INPUT_MOVE;
    input.x=x;input.y=y;input.timestamp_ns=uint64_t(now);
    const auto status=api->input(r->comp,&input);
    if(status!=PLF_OK&&status!=PLF_NOT_FOUND)return status;
    return drain_activation(r);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeNeedsOnboarding(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    return r&&r->first?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityLocked(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp)return PLF_INVALID_ARGUMENT;
    r->identity_provider.set_verified(false);
    r->identity.lock();
    r->startup_started=false;
    r->first=true;
    r->identity_attempted=false;
    r->command=0;
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityVerified(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp)return PLF_INVALID_ARGUMENT;
    // This JNI boundary is called only after PostlainSignedLease verifies the
    // server signature, subject, device, platform and expiry on Android.
    // IdentityGate remains the single native authority.
    r->identity_provider.set_verified(true);
    const auto auth=r->identity.authenticate();
    if(auth!=PLF_OK){r->identity_provider.set_verified(false);return auth;}
    r->identity_attempted=true;
    r->startup_machine.identity_verified(r->current_frame_ns);
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeModuleImage(JNIEnv* env,jobject,jlong h,jstring uri,jlong revision,jintArray argb,jint w,jint he){
    auto* r=reinterpret_cast<R*>(h);if(!r||!uri||!argb||revision<=0||w<=0||he<=0||w>4096||he>4096)return PLF_INVALID_ARGUMENT;
    const char* raw=env->GetStringUTFChars(uri,nullptr);if(!raw)return PLF_OUT_OF_MEMORY;std::string resource(raw);env->ReleaseStringUTFChars(uri,raw);
    if(resource.rfind("module://",0)!=0||resource.find("..")!=std::string::npos)return PLF_INVALID_ARGUMENT;
    const uint64_t count=uint64_t(w)*uint64_t(he);if(count>16ull*1024ull*1024ull||env->GetArrayLength(argb)!=static_cast<jsize>(count))return PLF_INVALID_ARGUMENT;
    std::vector<jint> pixels(static_cast<size_t>(count));env->GetIntArrayRegion(argb,0,static_cast<jsize>(count),pixels.data());if(env->ExceptionCheck())return PLF_INTERNAL_ERROR;
    std::vector<uint8_t> rgba;try{rgba.resize(static_cast<size_t>(count)*4u);}catch(...){return PLF_OUT_OF_MEMORY;}
    for(size_t i=0;i<static_cast<size_t>(count);++i){const uint32_t p=static_cast<uint32_t>(pixels[i]);const size_t o=i*4u;rgba[o]=uint8_t((p>>16)&255u);rgba[o+1]=uint8_t((p>>8)&255u);rgba[o+2]=uint8_t(p&255u);rgba[o+3]=uint8_t((p>>24)&255u);}
    const auto st=r->resources.provide_image(std::move(resource),uint32_t(w),uint32_t(he),std::move(rgba),static_cast<uint64_t>(revision));if(st==PLF_OK)(void)scene(*r);return st;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeStartupIcon(JNIEnv* env,jobject,jlong h,jintArray argb,jint w,jint he){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!argb||w<=0||he<=0||w>1024||he>1024)return PLF_INVALID_ARGUMENT;
    const uint64_t count=uint64_t(w)*uint64_t(he);if(count>1024ull*1024ull||env->GetArrayLength(argb)!=static_cast<jsize>(count))return PLF_INVALID_ARGUMENT;
    std::vector<jint> pixels(static_cast<size_t>(count));env->GetIntArrayRegion(argb,0,static_cast<jsize>(count),pixels.data());if(env->ExceptionCheck())return PLF_INTERNAL_ERROR;
    try{r->startup_icon_rgba.resize(static_cast<size_t>(count)*4u);}catch(...){return PLF_OUT_OF_MEMORY;}
    for(size_t i=0;i<static_cast<size_t>(count);++i){const uint32_t p=static_cast<uint32_t>(pixels[i]);const size_t o=i*4u;r->startup_icon_rgba[o]=uint8_t((p>>16)&255u);r->startup_icon_rgba[o+1]=uint8_t((p>>8)&255u);r->startup_icon_rgba[o+2]=uint8_t(p&255u);r->startup_icon_rgba[o+3]=uint8_t((p>>24)&255u);}
    r->startup_icon_w=static_cast<uint32_t>(w);r->startup_icon_h=static_cast<uint32_t>(he);
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeFont(JNIEnv* env,jobject,jlong h,jbyteArray glyphs){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp||!glyphs||env->GetArrayLength(glyphs)!=92160)return PLF_INVALID_ARGUMENT;
    jbyte* raw=env->GetByteArrayElements(glyphs,nullptr);
    if(!raw)return PLF_OUT_OF_MEMORY;
    pxc_bitmap_font atlas{};
    atlas.struct_size=sizeof(atlas);
    atlas.glyph_width=24;atlas.glyph_height=40;atlas.columns=16;
    atlas.first_codepoint=32;atlas.glyph_count=96;atlas.stride_bytes=384;
    atlas.alpha8=reinterpret_cast<const uint8_t*>(raw);
    const auto status=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR)->font_set(r->comp,&atlas);
    env->ReleaseByteArrayElements(glyphs,raw,JNI_ABORT);
    if(status==PLF_OK)r->gate.mark(postlain::product::Critical::Font);
    return status;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeForeground(JNIEnv*,jobject,jlong h){auto*r=reinterpret_cast<R*>(h);return r?r->host.enter_foreground():PLF_INVALID_ARGUMENT;}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeBackground(JNIEnv*,jobject,jlong h){auto*r=reinterpret_cast<R*>(h);return r?r->host.enter_background():PLF_INVALID_ARGUMENT;}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDistributionBegin(
    JNIEnv* env,jobject,jlong h,jstring id,jstring objectKey,jstring target,jlong version,jlong size,jlong digest,
    jlong minimumAbi,jint kind,jlong capabilities,jstring sha256,jlong platformAbi){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->module_runtime_ready||r->distribution_pending||!id||!objectKey||!target||!sha256||
       version<=0||size<=0||digest<=0||minimumAbi<0||capabilities<0||platformAbi<=0||kind<0||kind>2)return PLF_INVALID_ARGUMENT;
    const char* a=env->GetStringUTFChars(id,nullptr);const char* b=env->GetStringUTFChars(objectKey,nullptr);
    const char* d=env->GetStringUTFChars(target,nullptr);const char* e=env->GetStringUTFChars(sha256,nullptr);
    if(!a||!b||!d||!e){if(a)env->ReleaseStringUTFChars(id,a);if(b)env->ReleaseStringUTFChars(objectKey,b);if(d)env->ReleaseStringUTFChars(target,d);if(e)env->ReleaseStringUTFChars(sha256,e);return PLF_OUT_OF_MEMORY;}
    postlain::product::ArtifactSpec spec{};
    spec.id=a;spec.object_key=b;spec.target_directory=d;
    spec.version=static_cast<uint64_t>(version);spec.byte_size=static_cast<uint64_t>(size);
    spec.digest=static_cast<uint64_t>(digest);spec.minimum_abi=static_cast<uint64_t>(minimumAbi);
    spec.kind=static_cast<postlain::product::ArtifactKind>(kind);
    spec.capabilities=static_cast<uint64_t>(capabilities);spec.sha256=e;
    env->ReleaseStringUTFChars(id,a);env->ReleaseStringUTFChars(objectKey,b);env->ReleaseStringUTFChars(target,d);env->ReleaseStringUTFChars(sha256,e);
    auto st=r->distribution.begin(spec,static_cast<uint64_t>(platformAbi),"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata");
    if(st==PLF_OK)r->distribution_pending=true;return st;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDistributionCommit(
    JNIEnv* env,jobject,jlong h,jstring sha256,jboolean activationOk){
    auto* r=reinterpret_cast<R*>(h);if(!r||!r->distribution_pending||!sha256)return PLF_INVALID_STATE;
    const char* raw=env->GetStringUTFChars(sha256,nullptr);if(!raw)return PLF_OUT_OF_MEMORY;
    const std::string digest(raw);env->ReleaseStringUTFChars(sha256,raw);
    auto st=r->distribution.commit_verified_sha256(r->distribution.expected_size(),digest,true,activationOk==JNI_TRUE);
    if(st!=PLF_OK)return st; // Keep pending so Java catch -> abort can reset native state.
    if(r->distribution.artifact_kind()==postlain::product::ArtifactKind::Executable)st=r->distribution.activate();
    if(st!=PLF_OK)return st; // Activation failure also remains abortable.
    // Native trust/activation is complete. APK ownership transfers to PackageInstaller next;
    // no stale Activated/AwaitingOsInstall transaction may survive the handoff.
    r->distribution.reset();r->distribution_pending=false;return PLF_OK;
}
extern "C" JNIEXPORT jlong JNICALL Java_com_postlain_launcher_PostlainActivity_nativePlatformAbi(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r)return 0;
    // Distribution compatibility follows the Product platform ABI major.
    return 1;
}
extern "C" JNIEXPORT jlong JNICALL Java_com_postlain_launcher_PostlainActivity_nativeHostActionRequest(JNIEnv*,jobject,jlong h,jint action,jlong required,jlong deadline){
    auto* r=reinterpret_cast<R*>(h);if(!r||action<1||action>7||deadline<=0)return 0;uint64_t handle=0;
    const auto st=r->actions.request(static_cast<postlain::product::HostAction>(action),static_cast<uint64_t>(required),static_cast<uint64_t>(deadline),handle);
    return st==PLF_OK?static_cast<jlong>(handle):0;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeHostActionStart(JNIEnv*,jobject,jlong h,jlong actionHandle){
    auto* r=reinterpret_cast<R*>(h);return r?r->actions.start(static_cast<uint64_t>(actionHandle)):PLF_INVALID_ARGUMENT;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeHostActionComplete(JNIEnv*,jobject,jlong h,jlong actionHandle,jint status){
    auto* r=reinterpret_cast<R*>(h);return r?r->actions.complete(static_cast<uint64_t>(actionHandle),static_cast<plf_status>(status)):PLF_INVALID_ARGUMENT;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDistributionAbort(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;
    // Abort is idempotent and authoritative even after a partial/failed commit.
    r->distribution.reset();r->distribution_pending=false;return PLF_OK;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDestroy(JNIEnv*,jobject,jlong h){return kill(reinterpret_cast<R*>(h));}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeHostAction(JNIEnv*,jobject,jlong h){auto* r=reinterpret_cast<R*>(h);if(!r)return 0;const int a=static_cast<int>(r->pending_host_action);r->pending_host_action=static_cast<postlain::product::HostAction>(0);return a;}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeHostActionPayload(JNIEnv* env,jobject,jlong h){auto* r=reinterpret_cast<R*>(h);if(!r||r->pending_host_payload.empty())return nullptr;std::string p;p.swap(r->pending_host_payload);return env->NewStringUTF(p.c_str());}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeCommand(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);if(!r)return 0;const int command=r->command;r->command=0;return command;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeHighContrast(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);return r&&r->high_contrast?JNI_TRUE:JNI_FALSE;
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeLibraryAdd(JNIEnv* env,jobject,jlong h,jstring uri,jstring title,jstring mime){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!uri||!title)return PLF_INVALID_ARGUMENT;
    const char* u=env->GetStringUTFChars(uri,nullptr);
    const char* t=env->GetStringUTFChars(title,nullptr);
    const char* m=mime?env->GetStringUTFChars(mime,nullptr):nullptr;
    plf_status st=PLF_OUT_OF_MEMORY;
    if(u&&t){
        st=r->lib.add(u,t,m?m:"");
        if(st==PLF_OK){r->lib_dirty=true;if(!r->first)st=scene(*r);}
    }
    if(u)env->ReleaseStringUTFChars(uri,u);
    if(t)env->ReleaseStringUTFChars(title,t);
    if(m)env->ReleaseStringUTFChars(mime,m);
    return st;
}
// Returns the serialized Library once after each change, otherwise null.
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeLibrary(JNIEnv* env,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->lib_dirty)return nullptr;
    r->lib_dirty=false;
    const std::string data=r->lib.serialize();
    return data.empty()?nullptr:env->NewStringUTF(data.c_str());
}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeOpenUri(JNIEnv* env,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->open_uri.empty())return nullptr;
    std::string uri;uri.swap(r->open_uri);
    return env->NewStringUTF(uri.c_str());
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeRecover(JNIEnv*,jobject,jint component,jint status){
    if(component<0||component>=int(postlain::product::Component::Count))return int(postlain::product::RecoveryAction::Stop);
    return int(g_recovery.report(postlain::product::Component(component),plf_status(status)));
}
extern "C" JNIEXPORT void JNICALL Java_com_postlain_launcher_PostlainActivity_nativeRecovered(JNIEnv*,jobject,jint component){
    if(component>=0&&component<int(postlain::product::Component::Count))g_recovery.succeeded(postlain::product::Component(component));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeRecoveryMessage(JNIEnv* env,jobject,jint component,jint action){
    const auto c=component>=0&&component<int(postlain::product::Component::Count)?postlain::product::Component(component):postlain::product::Component::Bootstrap;
    return env->NewStringUTF(postlain::product::RecoveryManager::user_message(c,postlain::product::RecoveryAction(action)));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDiagnostics(JNIEnv* env,jobject){
    const std::string d=g_recovery.diagnostics();
    return env->NewStringUTF(d.c_str());
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeLibraryRejected(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);return r&&r->lib_rejected?JNI_TRUE:JNI_FALSE;
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeMode(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    return r&&r->mode==postlain::product::ModePreference::Console?1:0;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeSetMode(JNIEnv*,jobject,jlong h,jint mode){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||(mode!=0&&mode!=1))return PLF_INVALID_ARGUMENT;
    const auto next=mode==1?postlain::product::ModePreference::Console:postlain::product::ModePreference::Personal;
    if(r->mode==next)return PLF_OK;
    r->mode=next;
    return r->comp?scene(*r):PLF_OK;
}
// source: 0 touch, 1 gamepad (name identifies the family), 2 keyboard.
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeInputSource(JNIEnv* env,jobject,jlong h,jint source,jstring name){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||source<0||source>2)return PLF_INVALID_ARGUMENT;
    bool family_changed=false;
    // The name is passed only when the controller device changes; per-key calls pass null.
    if(source==1&&name){
        const char* chars=env->GetStringUTFChars(name,nullptr);
        if(!chars)return PLF_OUT_OF_MEMORY;
        const auto family=postlain::product::identify_controller(chars);
        env->ReleaseStringUTFChars(name,chars);
        family_changed=family!=r->family;
        r->family=family;
    }
    const auto in=source==0?postlain::product::InputSource::Touch:
                  source==1?postlain::product::InputSource::Gamepad:postlain::product::InputSource::Keyboard;
    (void)r->input.observe(in);
    return family_changed&&r->comp&&r->ui?scene(*r):PLF_OK;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTipSeen(JNIEnv*,jobject,jlong h){auto* r=reinterpret_cast<R*>(h);return r?static_cast<jint>(r->tip_seen):0;}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeSetTipSeen(JNIEnv*,jobject,jlong h,jint seen){auto* r=reinterpret_cast<R*>(h);if(!r||seen<0)return PLF_INVALID_ARGUMENT;constexpr uint32_t kKnown=(1u<<static_cast<uint32_t>(postlain::product::Tip::ConsoleFocus))|(1u<<static_cast<uint32_t>(postlain::product::Tip::PersonalSwitch))|(1u<<static_cast<uint32_t>(postlain::product::Tip::LibraryAdd));if((static_cast<uint32_t>(seen)&~kKnown)!=0)return PLF_INVALID_ARGUMENT;r->tip_seen=static_cast<uint32_t>(seen);return r->comp&&r->ui?scene(*r):PLF_OK;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeHaptic(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r)return JNI_FALSE;
    const bool pending=r->haptic_pending;
    r->haptic_pending=false;
    return pending?JNI_TRUE:JNI_FALSE;
}

extern "C" JNIEXPORT jshortArray JNICALL Java_com_postlain_launcher_PostlainActivity_nativeStartupChime(JNIEnv* env,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r)return nullptr;
    std::vector<int16_t> pcm(postlain::product::startup_chime_frames(postlain::product::kChimeSampleRate));
    const size_t written=postlain::product::render_startup_chime(pcm.data(),pcm.size(),postlain::product::kChimeSampleRate);
    jshortArray out=env->NewShortArray(jsize(written));
    if(!out)return nullptr;
    env->SetShortArrayRegion(out,0,jsize(written),reinterpret_cast<const jshort*>(pcm.data()));
    return out;
}

extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeAccessibility(JNIEnv* env,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r)return nullptr;
    auto prefs=r->a11y;
    prefs.high_contrast=r->high_contrast;
    const std::string text=postlain::product::serialize(prefs);
    return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeSetAccessibility(JNIEnv* env,jobject,jlong h,jstring text){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!text)return PLF_INVALID_ARGUMENT;
    const char* chars=env->GetStringUTFChars(text,nullptr);
    if(!chars)return PLF_OUT_OF_MEMORY;
    postlain::product::AccessibilityPrefs next;
    const auto st=postlain::product::deserialize(std::string(chars),next);
    env->ReleaseStringUTFChars(text,chars);
    if(st!=PLF_OK)return st;
    r->a11y=next;
    r->a11y.high_contrast=r->high_contrast;
    return PLF_OK;
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeSearch(JNIEnv* env,jobject,jlong h,jstring query){
    auto* r=reinterpret_cast<R*>(h);if(!r||!query)return PLF_INVALID_ARGUMENT;
    const char* q=env->GetStringUTFChars(query,nullptr);if(!q)return PLF_OUT_OF_MEMORY;
    std::string next(q);env->ReleaseStringUTFChars(query,q);
    if(next.size()>96)return PLF_INVALID_ARGUMENT;
    for(const unsigned char ch:next)if(ch<0x20&&ch!='\t')return PLF_INVALID_ARGUMENT;
    r->search_query=std::move(next);r->page=0;
    pfn_snapshot route{};route.struct_size=sizeof(route);auto st=r->napi->snapshot(r->nav,&route);if(st!=PLF_OK)return st;
    if(route.current_route!=2){st=r->napi->push(r->nav,2);if(st!=PLF_OK)return st;}
    return scene(*r);
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeInstalledAdd(JNIEnv* env,jobject,jlong h,jstring pkg,jstring label){
 auto*r=reinterpret_cast<R*>(h);if(!r||!pkg||!label)return PLF_INVALID_ARGUMENT;const char*p=env->GetStringUTFChars(pkg,nullptr);const char*l=env->GetStringUTFChars(label,nullptr);if(!p||!l){if(p)env->ReleaseStringUTFChars(pkg,p);if(l)env->ReleaseStringUTFChars(label,l);return PLF_OUT_OF_MEMORY;}auto s=r->installed.add(p,l);env->ReleaseStringUTFChars(pkg,p);env->ReleaseStringUTFChars(label,l);return s==PLF_ALREADY_EXISTS?PLF_OK:s;
}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeLaunchPackage(JNIEnv* env,jobject,jlong h){auto*r=reinterpret_cast<R*>(h);if(!r||r->launch_package.empty())return nullptr;std::string p;p.swap(r->launch_package);return env->NewStringUTF(p.c_str());}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeOverlayCapability(JNIEnv*,jobject,jlong h,jboolean available){auto*r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;r->overlay_capability=available==JNI_TRUE;return PLF_OK;}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeNotificationCapability(JNIEnv*,jobject,jlong h,jboolean available){auto*r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;r->notification_capability=available==JNI_TRUE;return PLF_OK;}
