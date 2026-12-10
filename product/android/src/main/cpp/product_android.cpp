#include <jni.h>
#include <string>
#include "platform/adapters/android/postlain_android_adapter.h"
#include "product/application/native_application_host.hpp"
#include "product/application/module_manager.hpp"
#include "product/application/module_runtime.hpp"
#include "product/application/distribution_transaction.hpp"

namespace {
struct R {
    plp_android_state state{};
    plp_adapter_v1 adapter{};
    postlain::product::NativeApplicationHost host{};
    postlain::product::ModuleManager modules{};
    postlain::product::ModuleRuntime module_runtime{};
    postlain::product::DistributionTransaction distribution{&module_runtime};
    bool module_runtime_ready=false;
    bool distribution_pending=false;
    R(jint width,jint height){
        adapter.struct_size=sizeof(adapter);
        if(plp_android_state_initialize(&state)!=PLF_OK ||
           plp_android_adapter_make(&state,&adapter)!=PLF_OK ||
           host.bootstrap(adapter)!=PLF_OK)return;
        if(width<=0||height<=0)return;
        pfa_experience_config config{};
        config.struct_size=sizeof(config);
        config.event_capacity=128;
        config.width=static_cast<unsigned>(width);
        config.height=static_cast<unsigned>(height);
        config.max_nodes=128;
        config.max_motions=64;
        config.max_voices=8;
        config.sample_rate=48000;
        config.frame_budget_ns=16666667ull;
        config.memory_budget_bytes=64ull*1024ull*1024ull;
        if(host.create_experience(config)!=PLF_OK)return;
        module_runtime_ready=module_runtime.initialize(host.context(),modules,host.services().modules())==PLF_OK;
    }
};
}
// Process lifetime keeps verified registrations alive across Activity recreation.
extern "C" JNIEXPORT jlong JNICALL Java_com_postlain_launcher_PostlainActivity_nativeCore(JNIEnv*,jobject,jint width,jint height){
    static R* const core=new R(width,height);
    return core->module_runtime_ready?reinterpret_cast<jlong>(core):0;
}
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDistributionBegin(
    JNIEnv* env,jobject,jlong h,jstring id,jstring objectKey,jstring target,jlong version,jlong size,jlong digest,
    jlong minimumAbi,jint kind,jlong capabilities,jstring sha256,jlong platformAbi){
    auto* r=reinterpret_cast<R*>(h);
    if(!r||!r->module_runtime_ready||r->distribution_pending||!id||!objectKey||!target||!sha256||
       version<=0||size<=0||digest<=0||minimumAbi<0||capabilities<0||platformAbi<=0||kind<0||kind>2)return PLF_INVALID_ARGUMENT;
    const char* a=env->GetStringUTFChars(id,nullptr);const char* b=env->GetStringUTFChars(objectKey,nullptr);
    const char* d=env->GetStringUTFChars(target,nullptr);const char* e=env->GetStringUTFChars(sha256,nullptr);
    if(!a||!b||!d||!e){if(a)env->ReleaseStringUTFChars(id,a);if(b)env->ReleaseStringUTFChars(objectKey,b);if(d)env->ReleaseStringUTFChars(target,d);if(e)env->ReleaseStringUTFChars(sha256,e);return PLF_OUT_OF_MEMORY;}
    postlain::product::ArtifactSpec spec{a,b,d,static_cast<uint64_t>(version),static_cast<uint64_t>(size),
      static_cast<uint64_t>(digest),static_cast<uint64_t>(minimumAbi),static_cast<postlain::product::ArtifactKind>(kind),
      static_cast<uint64_t>(capabilities),e};
    env->ReleaseStringUTFChars(id,a);env->ReleaseStringUTFChars(objectKey,b);env->ReleaseStringUTFChars(target,d);env->ReleaseStringUTFChars(sha256,e);
    auto st=r->distribution.begin(spec,static_cast<uint64_t>(platformAbi),"/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata");
    if(st==PLF_OK)r->distribution_pending=true;
    return st;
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
extern "C" JNIEXPORT jint JNICALL Java_com_postlain_launcher_PostlainActivity_nativeDistributionAbort(JNIEnv*,jobject,jlong h){
    auto* r=reinterpret_cast<R*>(h);if(!r)return PLF_INVALID_ARGUMENT;
    // Abort is idempotent and authoritative even after a partial/failed commit.
    r->distribution.reset();r->distribution_pending=false;return PLF_OK;
}