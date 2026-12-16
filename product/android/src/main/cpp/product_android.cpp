#include <jni.h>
#include <android/native_window_jni.h>
#include <android/native_window.h>
#include <android/log.h>
#include "product_scene.hpp"
namespace {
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
                    states.push_back({item.id,item.duration_ns,gate,item.first_run_only||(manifest.minimum_host_abi_minor==0&&(item.id=="warning"||item.id=="identity"))});
                }
                if(r->startup_module_valid){
                    r->wave=manifest.wave;r->sonic=manifest.sonic;r->startup_states=std::move(manifest.states);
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
    r->posted_frame=false;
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
    if(!r||!r->scene||!r->window||!r->gate.ready())return PLF_INVALID_STATE;
    r->last_frame_ns=uint64_t(now);
    if(r->first){
    const auto boot_before=r->startup_machine.state();
    if(!r->startup_started){if(!r->startup_machine_ready)return PLF_INVALID_STATE;r->startup_machine.begin(uint64_t(now),r->identity.authenticated());r->startup_started=true;}
    const bool boot_changed=r->startup_machine.update(uint64_t(now),true);
    if(r->startup_machine.complete()&&r->identity.authenticated())r->first=false;
    if(boot_changed||boot_before!=r->startup_machine.state()){const auto st=scene(*r);if(st!=PLF_OK)return st;}
    }
    if(const auto st=fade_timed_state(*r,uint64_t(now));st!=PLF_OK)return st;
    if(const auto st=wave_upload(*r,uint64_t(now));st!=PLF_OK)return st;
    pxc_frame f{};
    const auto status=r->host.experience().render(uint64_t(now),f);
    if(status!=PLF_OK)return status;
    if(!f.rgba8 || f.width!=r->w || f.height!=r->h ||
       f.stride_bytes<uint64_t(f.width)*4u)return PLF_INVALID_STATE;
    if(r->posted_frame&&f.scene_revision==r->last_post_revision&&f.quality_level==r->last_post_quality)return PLF_OK;
    // Reject a blank frame before posting it. A successful API return is not a visual qualification.
    bool visible=r->posted_frame;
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
    const int posted=ANativeWindow_unlockAndPost(r->window);
    if(posted==0){r->posted_frame=true;r->last_post_revision=f.scene_revision;r->last_post_quality=f.quality_level;}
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
        const auto destination=UniversalSearch::route(result.index);
        if(!destination)return PLF_NOT_FOUND;
        auto st=r.napi->enter_root(r.nav,1);if(st!=PLF_OK)return st;
        if(destination!=1){st=r.napi->push(r.nav,destination);if(st!=PLF_OK)return st;}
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
            if(is_node(*r,kRecentApp,event.node)){
                const auto* app=r->installed.continue_game();
                if(app){r->launch_package=app->package_name;r->command=7;}
                return PLF_OK;
            }
            if(is_node(*r,kAddApp,event.node)){r->command=13;return PLF_OK;}
            if(is_node(*r,kHomeSearch,event.node)){r->command=4;return PLF_OK;}
            if(is_node(*r,kPrev,event.node))return controller_intent(*r,postlain::product::ControllerAction::ShoulderLeft);
            if(is_node(*r,kNext,event.node))return controller_intent(*r,postlain::product::ControllerAction::ShoulderRight);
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
                const auto pg=postlain::product::paginate(ids.size(),6,r->workspace_page);
                for(size_t si=0;si<pg.count;++si){uint64_t node=0;if(r->uapi->node_for_key(r->ui,kKeySpaceBase+si,&node)==PLF_OK&&node==event.node){open_entry(*r,r->lib.entries()[ids[pg.first+si]]);return scene(*r);}}
            }
            uint64_t overlay_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyOverlay,&overlay_node)==PLF_OK&&overlay_node==event.node){
                postlain::product::GamingOverlayPolicy policy{};policy.os_overlay_capability=r->overlay_capability;policy.protected_content=false;
                if(!r->overlay_capability){r->command=14;return PLF_OK;}
                if(policy.availability()!=postlain::product::OverlayAvailability::Available)return PLF_OK;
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
                    case postlain::product::HubAction::Notifications:{auto st=r->napi->push(r->nav,8);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::Technology:{auto st=r->napi->push(r->nav,3);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::ModeSwitch:r->mode=r->mode==postlain::product::ModePreference::Console?postlain::product::ModePreference::Personal:postlain::product::ModePreference::Console;return scene(*r);
                    case postlain::product::HubAction::AddLibrary:r->command=1;return PLF_OK;
                    }
                }
            }
            uint64_t notifications_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyNotifications,&notifications_node)==PLF_OK&&notifications_node==event.node){auto st=r->napi->push(r->nav,8);return st==PLF_OK?scene(*r):st;}
            pfn_snapshot notice_route{};notice_route.struct_size=sizeof(notice_route);
            if(r->napi->snapshot(r->nav,&notice_route)==PLF_OK&&notice_route.current_route==8){
                const auto&items=r->notices.items();const size_t nc=std::min<size_t>(items.size(),6);
                for(size_t ni=0;ni<nc;++ni){uint64_t n=0;if(r->uapi->node_for_key(r->ui,kKeyNoticeBase+ni,&n)==PLF_OK&&n==event.node){r->notices.mark_read(items[items.size()-1-ni].id);return scene(*r);}}
            }
            uint64_t game_hub_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyGameHub,&game_hub_node)==PLF_OK&&game_hub_node==event.node){
                const auto st=r->napi->push(r->nav,6);return st==PLF_OK?scene(*r):st;
            }
            uint64_t quick_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyQuickPlay,&quick_node)==PLF_OK&&quick_node==event.node){
                const auto q=r->games.quick_play(r->lib,r->installed);if(q.installed){r->launch_package=q.installed->package_name;r->command=7;return PLF_OK;}if(!q.content)return PLF_NOT_FOUND;open_entry(*r,*q.content);return scene(*r);
            }
            if(active_route.current_route==6){
                const auto ids=r->games.games(r->lib);
                const auto& apps=r->installed.entries();
                const auto pg=postlain::product::paginate(ids.size()+apps.size(),5,r->game_page);
                for(size_t row=0;row<pg.count;++row){
                    if(!is_node(*r,kKeyGameBase+row,event.node))continue;
                    const size_t index=pg.first+row;
                    if(index<apps.size()){
                        r->launch_package=apps[index].package_name;r->command=7;return PLF_OK;
                    }
                    open_entry(*r,r->lib.entries()[ids[index-apps.size()]]);return scene(*r);
                }
            }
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
            const uint64_t keys[]={20,21,22,62};
            for(unsigned k=0;k<4;++k){uint64_t node=0;if(r->uapi->node_for_key(r->ui,keys[k],&node)!=PLF_OK||node!=event.node)continue;
                if(k==3)return controller_intent(*r,postlain::product::ControllerAction::Back);
                auto st=r->napi->push(r->nav,2+k);
                if(st!=PLF_OK)return st;
                return scene(*r);
            }
        }
        if(r->first&&event.kind==PXC_ACTION_ACTIVATE){
            const auto* state=postlain::product::find_presentation_state(r->startup_states,r->startup_machine.state());
            if(state)for(const auto& d:state->elements){
                if(d.kind!=postlain::product::PresentationElementKind::Button||d.action.empty())continue;
                uint64_t node=0;if(!r->uapi||!r->ui||r->uapi->node_for_key(r->ui,startup_key(*r,*state,d.key),&node)!=PLF_OK||event.node!=node)continue;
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
    if(r->first&&r->startup_machine.state()=="entry"&&r->identity.authenticated()&&
       (key==97||key==96||key==23||key==66)){
        if(action==0){r->startup_machine.request_enter();r->haptic_pending=true;}
        return PLF_OK;
    }
    if(action==0&&!r->first){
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
    if(action==0)r->entry_down=r->first&&r->startup_machine.state()=="entry"&&r->identity.authenticated();
    if(r->entry_down){
        if(action==1){
            r->entry_down=false;
            if(r->first&&r->identity.authenticated()&&r->startup_machine.state()=="entry"){
                r->startup_machine.request_enter();r->haptic_pending=true;
            }
        }
        return PLF_OK;
    }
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
// Only an already-open, authenticated Activity may restore its route after a Surface resize.
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeCurrentRoute(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->identity.authenticated()||!r->nav)return 0;
    pfn_snapshot route{};route.struct_size=sizeof(route);
    return r->napi->snapshot(r->nav,&route)==PLF_OK?static_cast<jint>(route.current_route):0;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeRestoreRoute(JNIEnv*,jobject,jlong h,jint route){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->identity.authenticated()||r->startup_started||r->window||!r->nav)return PLF_INVALID_STATE;
    if(route<1||static_cast<size_t>(route)>postlain::product::UniversalSearch::destination_count)return PLF_INVALID_ARGUMENT;
    if(route!=1){
        const auto status=r->napi->push(r->nav,static_cast<uint64_t>(route));
        if(status!=PLF_OK)return status;
    }
    r->first=false;
    return scene(*r);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTimelineActive(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->first)return JNI_FALSE;
    const auto state=r->startup_machine.state();
    return !r->a11y.reduced_motion||state=="boot"||state=="warning"?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeNavigateBack(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->nav)return JNI_FALSE;
    return controller_intent(*r,postlain::product::ControllerAction::Back)==PLF_OK?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeNeedsOnboarding(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    return r&&r->first?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityLocked(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp)return PLF_INVALID_ARGUMENT;
    r->identity_provider.set_verified(false);
    r->resources.invalidate("system://profile-avatar");r->profile_name.clear();r->profile_id.clear();
    r->identity.lock();r->notices=postlain::product::NotificationCenter{};
    if(r->nav){
        const auto status=r->napi->enter_root(r->nav,1);
        if(status!=PLF_OK)return status;
    }
    r->search_query.clear();r->page=0;r->settings_focus=SIZE_MAX;
    r->startup_started=false;r->entry_down=false;r->fade_state.clear();
    r->first=true;
    r->identity_attempted=false;
    r->command=0;
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityProfile(JNIEnv* env,jobject,jlong h,jstring name,jstring id){
    auto* r=reinterpret_cast<R*>(h);if(!r||!name||!id)return PLF_INVALID_ARGUMENT;
    const char* n=env->GetStringUTFChars(name,nullptr);if(!n)return PLF_OUT_OF_MEMORY;
    const char* i=env->GetStringUTFChars(id,nullptr);if(!i){env->ReleaseStringUTFChars(name,n);return PLF_OUT_OF_MEMORY;}
    r->profile_name=ascii_label(n,40);r->profile_id=ascii_label(i,48);
    env->ReleaseStringUTFChars(name,n);env->ReleaseStringUTFChars(id,i);return PLF_OK;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityVerified(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->comp)return PLF_INVALID_ARGUMENT;
    // Account admission is separate from signed feature entitlements.
    // IdentityGate remains the single native authority.
    r->identity_provider.set_verified(true);
    const auto auth=r->identity.authenticate();
    if(auth!=PLF_OK){r->identity_provider.set_verified(false);return auth;}
    r->identity_attempted=true;
    r->startup_machine.identity_verified(r->last_frame_ns);
    if(!r->profile_name.empty())r->notices.push({1,"POSTLAIN ID connected","",postlain::product::NoticePriority::Normal,false});
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityAvatar(JNIEnv* env,jobject,jlong h,jintArray argb,jint w,jint he){
    auto* r=reinterpret_cast<R*>(h);if(!r||!argb||w<1||he<1||w>256||he>256)return PLF_INVALID_ARGUMENT;
    const size_t count=size_t(w)*size_t(he);if(env->GetArrayLength(argb)!=static_cast<jsize>(count))return PLF_INVALID_ARGUMENT;
    try{
        std::vector<jint> pixels(count);std::vector<uint8_t> rgba(count*4);
        env->GetIntArrayRegion(argb,0,static_cast<jsize>(count),pixels.data());if(env->ExceptionCheck())return PLF_INTERNAL_ERROR;
        for(size_t i=0;i<count;++i){const uint32_t p=uint32_t(pixels[i]);rgba[i*4]=uint8_t(p>>16);rgba[i*4+1]=uint8_t(p>>8);rgba[i*4+2]=uint8_t(p);rgba[i*4+3]=uint8_t(p>>24);}
        return r->resources.provide_image("system://profile-avatar",uint32_t(w),uint32_t(he),std::move(rgba),r->last_frame_ns+1);
    }catch(...){return PLF_OUT_OF_MEMORY;}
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
    const auto st=r->resources.provide_image("system://app-icon",uint32_t(w),uint32_t(he),std::move(r->startup_icon_rgba),1);
    return st==PLF_OK?scene(*r):st;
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
    const auto before=r->input.mode();
    (void)r->input.observe(in);
    return (family_changed||before!=r->input.mode())&&r->comp&&r->ui?scene(*r):PLF_OK;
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
    std::vector<int16_t> pcm(postlain::product::startup_chime_frames(postlain::product::kChimeSampleRate,r->sonic));
    const size_t written=postlain::product::render_startup_chime(pcm.data(),pcm.size(),postlain::product::kChimeSampleRate,r->sonic);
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
 auto*r=reinterpret_cast<R*>(h);if(!r||!pkg||!label)return PLF_INVALID_ARGUMENT;const char*p=env->GetStringUTFChars(pkg,nullptr);const char*l=env->GetStringUTFChars(label,nullptr);if(!p||!l){if(p)env->ReleaseStringUTFChars(pkg,p);if(l)env->ReleaseStringUTFChars(label,l);return PLF_OUT_OF_MEMORY;}auto s=r->installed.add(p,l);env->ReleaseStringUTFChars(pkg,p);env->ReleaseStringUTFChars(label,l);if(s==PLF_ALREADY_EXISTS)return PLF_OK;
 if(s==PLF_OK&&!r->first&&r->ui){
     r->game_page=(r->installed.entries().size()-1)/5;
     return scene(*r);
 }
 return s;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeAppOpened(JNIEnv* env,jobject,jlong h,jstring pkg){
    auto*r=reinterpret_cast<R*>(h);
    if(!r||!pkg)return PLF_INVALID_ARGUMENT;
    const char* name=env->GetStringUTFChars(pkg,nullptr);
    if(!name)return PLF_OUT_OF_MEMORY;
    const auto status=r->installed.mark_opened(name);
    env->ReleaseStringUTFChars(pkg,name);
    return status==PLF_OK&&r->ui&&!r->first?scene(*r):status;
}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeLaunchPackage(JNIEnv* env,jobject,jlong h){auto*r=reinterpret_cast<R*>(h);if(!r||r->launch_package.empty())return nullptr;std::string p;p.swap(r->launch_package);return env->NewStringUTF(p.c_str());}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeOverlayCapability(JNIEnv*,jobject,jlong h,jboolean available){auto*r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;r->overlay_capability=available==JNI_TRUE;return PLF_OK;}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeNotificationCapability(JNIEnv*,jobject,jlong h,jboolean available){auto*r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;const bool changed=r->notification_capability!=(available==JNI_TRUE);
 r->notification_capability=available==JNI_TRUE;
 return changed&&r->ui&&!r->first?scene(*r):PLF_OK;}
