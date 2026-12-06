#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"

namespace postlain::product {
enum class ContentKind : uint8_t { Other = 0, Video, Audio, Image, Game, Document };

struct LibraryEntry {
    std::string uri;
    std::string title;
    std::string mime;
    ContentKind kind = ContentKind::Other;
    uint64_t opened_seq = 0; // 0 = never opened; larger = more recent
    std::string platform;       // optional user/provider metadata
    std::string collection;     // optional logical collection, no duplicated content
    std::string artwork_uri;    // optional content:// artwork granted by user/provider
    std::string launch_target;  // optional Android package/component or runtime target
    uint64_t resume_position_ms = 0;
};

// Explicit, user-granted content membership. Removing an entry never touches the
// original content. Not thread-safe: Product owner-thread only.
class ContentLibrary final {
public:
    static constexpr size_t kMaxEntries = 256;
    static constexpr size_t kMaxUri = 2048;
    static constexpr size_t kMaxTitle = 128;
    static constexpr size_t kMaxMime = 127;

    [[nodiscard]] plf_status add(std::string_view uri, std::string_view title,
                                 std::string_view mime) noexcept;
    [[nodiscard]] plf_status remove(std::string_view uri) noexcept;
    [[nodiscard]] plf_status mark_opened(std::string_view uri) noexcept;
    [[nodiscard]] plf_status set_metadata(std::string_view uri,std::string_view platform,
                                          std::string_view collection,std::string_view artwork_uri,
                                          std::string_view launch_target) noexcept;
    [[nodiscard]] plf_status set_resume_position(std::string_view uri,uint64_t position_ms) noexcept;
    // Indices into entries(), case-insensitive title match, most recently added first.
    [[nodiscard]] std::vector<size_t> search(std::string_view query) const noexcept;
    [[nodiscard]] std::vector<size_t> filter(ContentKind kind,std::string_view platform={},
                                              std::string_view collection={}) const noexcept;
    // Most recently opened entry, for Continue Session; nullptr if none.
    [[nodiscard]] const LibraryEntry* continue_entry() const noexcept;
    [[nodiscard]] const std::vector<LibraryEntry>& entries() const noexcept { return entries_; }
    [[nodiscard]] size_t size() const noexcept { return entries_.size(); }

    // Versioned, line-based, escaped text; deserialize rejects corrupt input atomically.
    [[nodiscard]] std::string serialize() const noexcept;
    [[nodiscard]] plf_status deserialize(std::string_view data) noexcept;

    [[nodiscard]] static ContentKind classify(std::string_view mime) noexcept;

private:
    std::vector<LibraryEntry> entries_;
    uint64_t sequence_ = 0;
};
} // namespace postlain::product
