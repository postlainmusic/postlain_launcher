#include "product/application/native_application_host.hpp"
#include "platform/adapters/android/postlain_android_adapter.h"
#include "framework/ui/abi/postlain_ui.h"
#include <cstdio>
#include <cstddef>

using postlain::product::NativeApplicationHost;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); return 1; } } while(false)

int main() {
    plp_android_state state{};
    CHECK(plp_android_state_initialize(&state) == PLF_OK);
    plp_adapter_v1 adapter{};
    adapter.struct_size = sizeof(adapter);
    CHECK(plp_android_adapter_make(&state,&adapter) == PLF_OK);

    NativeApplicationHost host;
    CHECK(!host.ready());
    CHECK(host.shutdown(50) == PLF_OK);
    plp_adapter_v1 invalid{};
    CHECK(host.bootstrap(invalid) != PLF_OK);
    CHECK(!host.ready());
    CHECK(host.context().borrowed_application() == nullptr);
    CHECK(host.bootstrap(adapter) == PLF_OK);
    CHECK(host.bootstrap(adapter) == PLF_INVALID_STATE);
    CHECK(host.ready());
    CHECK(host.context().prepared());
    CHECK(host.ready());
    CHECK(host.create_experience(pfa_experience_config{}) == PLF_INVALID_ARGUMENT);
    pfa_experience_config config{};
    config.struct_size = sizeof(config);
    config.event_capacity = 16; config.width = 320; config.height = 180;
    config.max_nodes = 8; config.max_motions = 4; config.max_voices = 1;
    config.sample_rate = 48000;
    config.frame_budget_ns = 16666667;
    config.memory_budget_bytes = 2*1024*1024;
    CHECK(host.create_experience(config) == PLF_OK);
    pxc_runtime* compositor = nullptr;
    CHECK(host.experience().borrow_composition(compositor) == PLF_OK);
    CHECK(compositor != nullptr);
    const auto* ui_api = pfu_get_api(PFU_ABI_MAJOR, PFU_ABI_MINOR);
    CHECK(ui_api != nullptr);
    pfu_session* ui = nullptr;
    CHECK(ui_api->create(compositor, 16, &ui) == PLF_OK);
    pfu_element elements[3]{};
    elements[0].struct_size=sizeof(pfu_element);
    elements[0].key=1; elements[0].kind=PXC_COMPONENT_CARD;
    elements[0].style_id=1; elements[0].flags=PXC_VISIBLE;
    elements[0].width=320;elements[0].height=180;
    elements[0].label={"POSTLAIN",8};
    elements[1].struct_size=sizeof(pfu_element);
    elements[1].key=2;elements[1].parent_key=1;
    elements[1].kind=PXC_COMPONENT_LABEL;
    elements[1].width=200;elements[1].height=40;
    elements[1].label={"Welcome",7};
    elements[2].struct_size=sizeof(pfu_element);
    elements[2].key=3;elements[2].parent_key=1;
    elements[2].kind=PXC_COMPONENT_BUTTON;
    elements[2].x=25;elements[2].y=75;
    elements[2].width=120;elements[2].height=45;
    elements[2].label={"Continue",8};
    CHECK(ui_api->reconcile(ui,elements,3)==PLF_OK);
    uint64_t select=0;
    CHECK(ui_api->node_for_key(ui,3,&select)==PLF_OK);
    const auto* composer_api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
    CHECK(composer_api->focus_set(compositor,select)==PLF_OK);
    // Keep the UI reconciled while qualifying a real rendered frame.
    ple_surface surface{};
    surface.struct_size = sizeof(surface);
    surface.width = 320; surface.height = 180;
    surface.generation = 1;
    surface.native_surface = &state;
    CHECK(host.surface_created(surface) == PLF_OK);
    CHECK(host.experience().attached());
    pxc_frame frame{};
    CHECK(host.experience().render(16666667ull,frame)==PLF_OK);
    CHECK(frame.rgba8!=nullptr);
    CHECK(frame.width==320 && frame.height==180);
    CHECK(frame.stride_bytes>=frame.width*4u);
    bool varied=false;
    const unsigned char* origin=frame.rgba8;
    for(unsigned y=0;y<frame.height && !varied;++y){
        const unsigned char* row=frame.rgba8+size_t(y)*frame.stride_bytes;
        for(unsigned x=0;x<frame.width;++x){
            const unsigned char* p=row+size_t(x)*4u;
            if(p[0]!=origin[0]||p[1]!=origin[1]||p[2]!=origin[2]){
                varied=true; break;
            }
        }
    }
    CHECK(varied && "first frame must contain nonuniform UI pixels");
    CHECK(host.surface_destroyed() == PLF_OK);
    CHECK(host.surface_destroyed() == PLF_OK);
    CHECK(host.surface_created(surface) != PLF_OK);
    CHECK(!host.experience().attached());
    surface.generation = 2;
    CHECK(host.surface_created(surface) == PLF_OK);
    CHECK(host.enter_foreground() == PLF_OK);
    CHECK(host.enter_foreground() == PLF_OK);
    CHECK(host.enter_background() == PLF_OK);
    CHECK(host.enter_background() == PLF_OK);
    CHECK(host.suspend() == PLF_OK);
    CHECK(host.resume() == PLF_OK);
    CHECK(ui_api->destroy_checked(&ui)==PLF_OK);
    CHECK(host.shutdown(50) == PLF_OK);
    CHECK(host.shutdown(50) == PLF_OK);
    CHECK(!host.experience().valid());
    CHECK(!host.ready());
    CHECK(host.bootstrap(adapter) == PLF_OK);
    CHECK(host.shutdown(50) == PLF_OK);
    for (unsigned i=0;i<32;++i) {
        CHECK(host.bootstrap(adapter) == PLF_OK);
        CHECK(host.context().prepared());
        CHECK(host.shutdown(50) == PLF_OK);
        CHECK(!host.ready());
        CHECK(!host.context().prepared());
        CHECK(host.context().borrowed_application() == nullptr);
    }
    std::puts("POSTLAIN native host surface ownership PASS");
    return 0;
}
