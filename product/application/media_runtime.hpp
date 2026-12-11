#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class MediaKind:uint8_t{Audio=1,Video=2};
enum class MediaState:uint8_t{Idle=0,Ready,Playing,Paused,Ended,Failed};
struct MediaSource{std::string module,uri;MediaKind kind=MediaKind::Audio;bool streaming=false,background=false;};
struct MediaSession{uint64_t id=0;MediaSource source;MediaState state=MediaState::Idle;uint64_t position_ms=0,duration_ms=0;};
class MediaRuntime final{std::vector<MediaSession> sessions_;uint64_t next_=1;public:[[nodiscard]] plf_status open(MediaSource,uint64_t duration_ms,uint64_t&);[[nodiscard]] plf_status play(uint64_t)noexcept;[[nodiscard]] plf_status pause(uint64_t)noexcept;[[nodiscard]] plf_status seek(uint64_t,uint64_t)noexcept;[[nodiscard]] plf_status close(uint64_t)noexcept;[[nodiscard]] const MediaSession* session(uint64_t)const noexcept;};
}
