#include "product/application/content_library.hpp"
#include "product/application/accessibility.hpp"
#include "product/application/input_mode.hpp"
#include "product/application/layout.hpp"
#include <cmath>
#include <cstdio>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); return 1; } } while(false)

int main() {
    for(auto mode:{Mode::Console,Mode::Personal}){
        const auto tiles=home_tiles(mode);
        unsigned seen=0;
        for(const auto& t:tiles){
            CHECK(t.x>=0&&t.y>=0&&t.w>0&&t.h>0&&t.x+t.w<=1&&t.y+t.h<=1);
            seen|=1u<<static_cast<unsigned>(t.action);
            for(const auto& b:tiles)if(&b!=&t){
                CHECK(t.x+t.w<=b.x||b.x+b.w<=t.x||t.y+t.h<=b.y||b.y+b.h<=t.y);
            }
        }
        CHECK(seen==(mode==Mode::Console?484u:2019u));
        if(mode==Mode::Console)CHECK(tiles.back().x>.6f&&tiles.back().y>.7f);
    }
    ContentLibrary lib;
    CHECK(lib.add("content://a/1", "Alpha Quest", "video/mp4") == PLF_OK);
    CHECK(lib.add("content://a/1", "Dup", "video/mp4") == PLF_ALREADY_EXISTS);
    CHECK(lib.add("file:///sdcard/x", "Raw path", "") == PLF_INVALID_ARGUMENT);
    CHECK(lib.add("content://a/2", "", "") == PLF_INVALID_ARGUMENT);
    CHECK(lib.add("content://a/2", "bad\ntitle", "") == PLF_INVALID_ARGUMENT);
    CHECK(lib.add("content://a/2", "Beta Song \\x", "audio/flac") == PLF_OK);
    CHECK(lib.add("content://a/3", "Gamma", "application/vnd.android.package-archive") == PLF_OK);
    CHECK(lib.entries()[0].kind == ContentKind::Video && lib.entries()[1].kind == ContentKind::Audio);
    CHECK(lib.entries()[2].kind == ContentKind::Game);

    CHECK(lib.search("").size() == 3 && lib.search("")[0] == 2);
    CHECK(lib.search("ALPHA").size() == 1 && lib.search("zzz").empty());

    CHECK(lib.continue_entry() == nullptr);
    CHECK(lib.mark_opened("content://a/1") == PLF_OK);
    CHECK(lib.mark_opened("content://a/3") == PLF_OK);
    CHECK(lib.mark_opened("content://missing") == PLF_NOT_FOUND);
    CHECK(lib.continue_entry() && lib.continue_entry()->uri == "content://a/3");

    const std::string saved = lib.serialize();
    ContentLibrary copy;
    CHECK(copy.deserialize(saved) == PLF_OK);
    CHECK(copy.size() == 3 && copy.entries()[1].title == "Beta Song \\x");
    CHECK(copy.continue_entry() && copy.continue_entry()->uri == "content://a/3");
    CHECK(copy.mark_opened("content://a/2") == PLF_OK);
    CHECK(copy.continue_entry()->uri == "content://a/2"); // sequence resumes after restore

    // Corrupt input must leave the existing state untouched.
    CHECK(copy.deserialize("PLIB1\ncontent://x\tT\tm\tnotnum\n") == PLF_INVALID_ARGUMENT);
    CHECK(copy.deserialize("BAD\n") == PLF_INVALID_ARGUMENT);
    CHECK(copy.deserialize("PLIB1\ncontent://x\tT") == PLF_INVALID_ARGUMENT);
    CHECK(copy.size() == 3);
    CHECK(copy.deserialize("PLIB1\n") == PLF_OK && copy.size() == 0);

    CHECK(lib.remove("content://a/2") == PLF_OK && lib.remove("content://a/2") == PLF_NOT_FOUND);
    CHECK(lib.size() == 2);

    ContentLibrary full;
    for (size_t i = 0; i < ContentLibrary::kMaxEntries; ++i)
        CHECK(full.add("content://f/" + std::to_string(i), "t", "") == PLF_OK);
    CHECK(full.add("content://f/over", "t", "") == PLF_QUEUE_FULL);

    const Layout land = compute_layout(Mode::Console, 640, 360);
    const Layout port = compute_layout(Mode::Personal, 360, 640);
    CHECK(land.mode == Mode::Console && land.columns == 2);
    CHECK(port.mode == Mode::Personal && port.columns == 1);
    CHECK(land.rows >= 1 && land.rows <= 8 && port.rows >= 1 && port.rows <= 8);
    CHECK(land.top + land.rows * land.row_height <= 360.0f);
    CHECK(port.top + port.rows * port.row_height <= 640.0f);
    CHECK(compute_layout(Mode::Personal, 0, 0).per_page() >= 1);
    CHECK(compute_layout(Mode::Personal, 640, 360).mode == Mode::Personal);
    CHECK(compute_layout(Mode::Console, 360, 640).mode == Mode::Console);

    const Layout big = compute_layout(Mode::Console, 640, 360, 1.6f);
    CHECK(big.columns == 1 && big.row_height > land.row_height && big.rows >= 1);
    CHECK(big.top + big.rows * big.row_height <= 360.0f);
    CHECK(compute_layout(Mode::Console, 640, 360, 1.0f).row_height == land.row_height);

    AccessibilityPrefs prefs;
    prefs.ui_scale = 9.0f;
    prefs.reduced_motion = true;
    CHECK(clamp_ui_scale(prefs.ui_scale) == AccessibilityPrefs::kMaxScale);
    CHECK(clamp_ui_scale(0.0f) == AccessibilityPrefs::kMinScale && clamp_ui_scale(NAN) == 1.0f);
    CHECK(motion_scale(prefs) == 0.0f && motion_scale({}) == 1.0f);
    AccessibilityPrefs back;
    CHECK(deserialize(serialize(prefs), back) == PLF_OK);
    CHECK(back.ui_scale == AccessibilityPrefs::kMaxScale && back.reduced_motion && !back.high_contrast);
    AccessibilityPrefs untouched = back;
    CHECK(deserialize("PACC1\nabc\t1\t0\n", untouched) == PLF_INVALID_ARGUMENT);
    CHECK(deserialize("PACC1\n1.0\t2\t0\n", untouched) == PLF_INVALID_ARGUMENT);
    CHECK(deserialize("BAD\n1.0\t1\t0\n", untouched) == PLF_INVALID_ARGUMENT);
    CHECK(deserialize("PACC1\n1.0\t1\t0", untouched) == PLF_INVALID_ARGUMENT);
    CHECK(untouched.ui_scale == back.ui_scale && untouched.reduced_motion);

    InputModeTracker input;
    CHECK(input.mode() == InputMode::Touch && !input.focus_visible());
    CHECK(input.observe(InputSource::Gamepad) && input.focus_visible());
    CHECK(input.hint_style() == HintStyle::Gamepad);
    CHECK(!input.observe(InputSource::System) && input.mode() == InputMode::Gamepad);
    CHECK(!input.observe(InputSource::Gamepad));
    CHECK(input.observe(InputSource::Keyboard) && input.hint_style() == HintStyle::Keyboard);
    CHECK(input.observe(InputSource::Touch) && input.hint_style() == HintStyle::None);

    Page p = paginate(10, 4, 0);
    CHECK(p.first == 0 && p.count == 4 && p.pages == 3);
    p = paginate(10, 4, 99);
    CHECK(p.page == 2 && p.first == 8 && p.count == 2);
    p = paginate(0, 4, 5);
    CHECK(p.pages == 1 && p.count == 0 && p.first == 0);
    std::puts("product shell tests passed");
    return 0;
}
