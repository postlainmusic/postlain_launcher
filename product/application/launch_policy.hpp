#pragma once
#include <string>
#include "product/application/content_library.hpp"
namespace postlain::product {
enum class LaunchAvailability:unsigned char{Ready,NeedsRuntime,Unavailable};
struct LaunchDecision{LaunchAvailability availability=LaunchAvailability::Unavailable;std::string target;bool resume=false;uint64_t resume_position_ms=0;};
[[nodiscard]] LaunchDecision plan_launch(const LibraryEntry&,bool target_available,bool runtime_available) noexcept;
}
