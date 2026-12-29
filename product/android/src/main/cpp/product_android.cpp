#include <cstdlib>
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
    const bool boot_changed=r->startup_machine.update(uint64_t(now),r->gate.ready());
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
    if(posted==0&&r->first&&!r->identity_presented&&r->startup_machine.state()=="identity"){
        r->identity_presented=true;
        __android_log_print(ANDROID_LOG_INFO,"POSTLAIN-STARTUP","POSTLAIN_IDENTITY_PRESENTED");
    }
    if(posted==0){r->posted_frame=true;r->last_post_revision=f.scene_revision;r->last_post_quality=f.quality_level;}
    return posted==0?static_cast<jint>(PLF_OK):static_cast<jint>(PLF_INVALID_STATE);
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
        if(action==0&&r->gate.ready()){r->startup_machine.request_enter();r->haptic_pending=true;}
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
            if(r->first&&r->identity.authenticated()&&r->startup_machine.state()=="entry"&&r->gate.ready()){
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
    if(!r->profile_name.empty())r->notices.push({1,"notice.identity.connected","",postlain::product::NoticePriority::Normal,false});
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
    if(!r||!r->comp||!glyphs||env->GetArrayLength(glyphs)!=48*80*96)return PLF_INVALID_ARGUMENT;
    jbyte* raw=env->GetByteArrayElements(glyphs,nullptr);
    if(!raw)return PLF_OUT_OF_MEMORY;
    pxc_bitmap_font atlas{};
    atlas.struct_size=sizeof(atlas);
    atlas.glyph_width=48;atlas.glyph_height=80;atlas.columns=16;
    atlas.first_codepoint=32;atlas.glyph_count=96;atlas.stride_bytes=768;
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

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeRefreshLibrary(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->identity.authenticated())return PLF_INVALID_STATE;
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeLibraryAdd(JNIEnv* env,jobject,jlong h,jstring uri,jstring title,jstring mime,jboolean redraw){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!uri||!title)return PLF_INVALID_ARGUMENT;
    const char* u=env->GetStringUTFChars(uri,nullptr);
    const char* t=env->GetStringUTFChars(title,nullptr);
    const char* m=mime?env->GetStringUTFChars(mime,nullptr):nullptr;
    plf_status st=PLF_OUT_OF_MEMORY;
    if(u&&t){
        st=r->lib.add(u,t,m?m:"");
        if(st==PLF_OK){r->lib_dirty=true;if(redraw==JNI_TRUE&&!r->first)st=scene(*r);}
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
    if(!r||!r->sonic.enabled||r->a11y.reduced_motion)return nullptr;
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

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeGameSearch(JNIEnv* env,jobject,jlong h,jstring query){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!query||!r->identity.authenticated())return PLF_INVALID_ARGUMENT;
    const char* q=env->GetStringUTFChars(query,nullptr);
    if(!q)return PLF_OUT_OF_MEMORY;
    std::string next(q);
    env->ReleaseStringUTFChars(query,q);
    if(next.size()>96)return PLF_INVALID_ARGUMENT;
    pfn_snapshot route{};route.struct_size=sizeof(route);
    auto st=r->napi->snapshot(r->nav,&route);
    if(st!=PLF_OK)return st;
    if(route.current_route!=6){
        st=r->napi->push(r->nav,6);
        if(st!=PLF_OK)return st;
        r->game_source=0;
    }
    r->game_query=std::move(next);
    r->game_page=0;
    return scene(*r);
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
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeHome(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->nav||!r->identity.authenticated())return PLF_INVALID_STATE;
    const auto status=r->napi->enter_root(r->nav,1);
    if(status!=PLF_OK)return status;
    r->search_query.clear();
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeUnpin(JNIEnv* env,jobject,jlong h,jstring pkg){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!pkg)return PLF_INVALID_ARGUMENT;
    const char* name=env->GetStringUTFChars(pkg,nullptr);
    if(!name)return PLF_OUT_OF_MEMORY;
    const auto status=r->installed.remove(name);
    r->hero_slot=0;
    env->ReleaseStringUTFChars(pkg,name);
    if(status!=PLF_OK&&status!=PLF_NOT_FOUND)return status;
    if(r->first)return PLF_OK;
    return scene(*r);
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeAppOpened(JNIEnv* env,jobject,jlong h,jstring pkg){
    auto*r=reinterpret_cast<R*>(h);
    if(!r||!pkg)return PLF_INVALID_ARGUMENT;
    const char* name=env->GetStringUTFChars(pkg,nullptr);
    if(!name)return PLF_OUT_OF_MEMORY;
    const auto status=r->installed.mark_opened(name);
    if(status==PLF_OK){r->recent_file=false;r->hero_slot=0;}
    env->ReleaseStringUTFChars(pkg,name);
    return status==PLF_OK&&r->ui&&!r->first?scene(*r):status;
}
extern "C" JNIEXPORT jstring JNICALL Java_com_postlain_launcher_PostlainActivity_nativeTakeLaunchPackage(JNIEnv* env,jobject,jlong h){auto*r=reinterpret_cast<R*>(h);if(!r||r->launch_package.empty())return nullptr;std::string p;p.swap(r->launch_package);return env->NewStringUTF(p.c_str());}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeOverlayCapability(JNIEnv*,jobject,jlong h,jboolean available){auto*r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;r->overlay_capability=available==JNI_TRUE;return PLF_OK;}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeNotificationCapability(JNIEnv*,jobject,jlong h,jboolean available){auto*r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;const bool changed=r->notification_capability!=(available==JNI_TRUE);
 r->notification_capability=available==JNI_TRUE;
 return changed&&r->ui&&!r->first?scene(*r):PLF_OK;}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeShelfIcon(
    JNIEnv* env,jobject,jlong h,jint slot,jstring pkg,jintArray argb) {
    auto* r=reinterpret_cast<R*>(h);
    constexpr int side=384;
    if(!r||!pkg||!argb||slot<0||slot>=4||size_t(slot)>=r->installed.entries().size()||
       env->GetArrayLength(argb)!=side*side)return PLF_INVALID_ARGUMENT;
    const char* name=env->GetStringUTFChars(pkg,nullptr);
    if(!name)return PLF_OUT_OF_MEMORY;
    const auto& current=r->installed.entries()[size_t(slot)].package_name;
    const bool same=current==name;
    env->ReleaseStringUTFChars(pkg,name);
    if(!same)return PLF_NOT_FOUND;
    try {
        std::vector<jint> src(side*side);
        std::vector<uint8_t> rgba(side*side*4);
        env->GetIntArrayRegion(argb,0,side*side,src.data());
        if(env->ExceptionCheck())return PLF_INTERNAL_ERROR;
        for(size_t i=0;i<src.size();++i){
            const auto p=uint32_t(src[i]);
            rgba[i*4]=uint8_t(p>>16); rgba[i*4+1]=uint8_t(p>>8);
            rgba[i*4+2]=uint8_t(p); rgba[i*4+3]=uint8_t(p>>24);
        }
        pxc_texture tex{};
        tex.struct_size=sizeof(tex); tex.id=0x504c49434f4e00ull+uint64_t(slot);
        tex.width=side; tex.height=side; tex.stride_bytes=side*4; tex.rgba8=rgba.data();
        auto status=r->uapi->texture(r->ui,&tex);
        if(status==PLF_OK)r->shelf_icons[size_t(slot)]=current;
        return status;
    }catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeContentOpened(
    JNIEnv* env,jobject,jlong h,jstring uri){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!uri||r->first)return PLF_INVALID_ARGUMENT;
    const char* raw=env->GetStringUTFChars(uri,nullptr);
    if(!raw)return PLF_OUT_OF_MEMORY;
    const auto status=r->lib.mark_opened(raw);
    env->ReleaseStringUTFChars(uri,raw);
    if(status!=PLF_OK)return status;
    r->lib_dirty=true;
    r->recent_file=true;
    return scene(*r);
}
extern "C" JNIEXPORT void JNICALL Java_com_postlain_launcher_PostlainActivity_nativeRecentFile(
    JNIEnv*,jobject,jlong h,jboolean file){
    auto* r=reinterpret_cast<R*>(h);
    if(r)r->recent_file=file==JNI_TRUE;
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativePalette(
    JNIEnv*,jobject,jlong h,jint palette){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||palette<0||palette>3)return PLF_INVALID_ARGUMENT;
    if(r->palette==unsigned(palette))return PLF_OK;
    r->palette=unsigned(palette);
    r->wave_uploaded=false;
    if(r->first||!r->ui)return PLF_OK;
    try{return scene(*r);}catch(...){return PLF_INTERNAL_ERROR;}
}

// Presentation consumers read only authenticated, reconciled UI, never an identity action.
extern "C" JNIEXPORT jlong JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDisplayRevision(
    JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    return !r||r->first||!r->identity.authenticated()?0:jlong(r->display_revision);
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDisplayNodes(
    JNIEnv* env,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->ui||!r->identity.authenticated())return nullptr;
    try{
        uint64_t focus=0;
        if(r->input.mode()!=postlain::product::InputMode::Touch){
            const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
            size_t at=0;
            while(at<r->display_nodes.size()){
                const auto key=std::strtoull(r->display_nodes.c_str()+at,nullptr,10);
                uint64_t id=0;
                pxc_accessibility info{};info.struct_size=sizeof(info);
                if(r->uapi->node_for_key(r->ui,key,&id)==PLF_OK&&api->accessibility_get(r->comp,id,&info)==PLF_OK&&info.focused){
                    focus=key;break;
                }
                auto next=r->display_nodes.find('\n',at);
                if(next==std::string::npos)break;
                at=next+1;
            }
        }
        auto data=std::to_string(focus)+" "+std::to_string(r->hero_slot)+" "+
            std::to_string(r->a11y.ui_scale)+" "+(r->a11y.reduced_motion?"1 ":"0 ")+
            (r->high_contrast?"1 ":"0 ")+std::to_string(r->palette)+"\n"+r->display_nodes;
        auto out=env->NewByteArray(jsize(data.size()));
        if(out)env->SetByteArrayRegion(out,0,jsize(data.size()),reinterpret_cast<const jbyte*>(data.data()));
        return out;
    }catch(...){return nullptr;}
}

// Owned by the foreground Activity. Use Java strings for the modified UTF-8
// originally received from Android's document picker.
extern "C" JNIEXPORT jobjectArray JNICALL Java_com_postlain_launcher_PostlainActivity_nativeFileIndex(
    JNIEnv* env,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->identity.authenticated())return nullptr;
    auto stringClass=env->FindClass("java/lang/String");
    if(!stringClass)return nullptr;
    const auto& entries=r->lib.entries();
    auto out=env->NewObjectArray(jsize(entries.size()*5),stringClass,nullptr);
    if(!out)return nullptr;
    jsize at=0;
    for(auto it=entries.rbegin();it!=entries.rend();++it){
        const char* fields[]={it->title.c_str(),it->uri.c_str(),it->platform.c_str(),
            it->mime.c_str(),it->kind==postlain::product::ContentKind::Game?"game":"file"};
        for(auto field:fields){
            auto value=env->NewStringUTF(field);
            if(!value)return nullptr;
            env->SetObjectArrayElement(out,at++,value);
            env->DeleteLocalRef(value);
            if(env->ExceptionCheck())return nullptr;
        }
    }
    return out;
}

extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDestination(
    JNIEnv*,jobject,jlong h,jint route){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||r->first||!r->identity.authenticated()||route<2||route>8)return PLF_INVALID_ARGUMENT;
    try{
        pfn_snapshot current{};current.struct_size=sizeof(current);
        auto st=r->napi->snapshot(r->nav,&current);
        if(st!=PLF_OK)return st;
        if(route==2){r->search_query.clear();r->page=0;r->library_kind=-1;}
        if(route==6){r->game_query.clear();r->game_page=0;r->game_source=0;}
        if(current.current_route!=uint64_t(route))st=r->napi->push(r->nav,uint64_t(route));
        return st==PLF_OK?scene(*r):st;
    }catch(...){return PLF_INTERNAL_ERROR;}
}

extern "C" JNIEXPORT jboolean JNICALL Java_com_postlain_launcher_PostlainActivity_nativeIdentityPresented(
    JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);
    return r&&r->identity_presented&&r->first&&r->startup_machine.state()=="identity"?JNI_TRUE:JNI_FALSE;
}
