#include "product/application/content_library.hpp"
#include "product/application/layout.hpp"
#include <cstdio>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); return 1; } } while(false)

int main() {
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

    const Layout land = compute_layout(640, 360);
    const Layout port = compute_layout(360, 640);
    CHECK(land.mode == Mode::Console && land.columns == 2);
    CHECK(port.mode == Mode::Personal && port.columns == 1);
    CHECK(land.rows >= 1 && land.rows <= 8 && port.rows >= 1 && port.rows <= 8);
    CHECK(land.top + land.rows * land.row_height <= 360.0f);
    CHECK(port.top + port.rows * port.row_height <= 640.0f);
    CHECK(compute_layout(0, 0).per_page() >= 1);

    Page p = paginate(10, 4, 0);
    CHECK(p.first == 0 && p.count == 4 && p.pages == 3);
    p = paginate(10, 4, 99);
    CHECK(p.page == 2 && p.first == 8 && p.count == 2);
    p = paginate(0, 4, 5);
    CHECK(p.pages == 1 && p.count == 0 && p.first == 0);
    std::puts("product shell tests passed");
    return 0;
}
