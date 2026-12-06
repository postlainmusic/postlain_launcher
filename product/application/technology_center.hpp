#pragma once
#include <cstdint>
namespace postlain::product {
enum class MetricAvailability:uint8_t{Unknown,Available};
struct TechnologySnapshot{MetricAvailability cpu=MetricAvailability::Unknown,memory=MetricAvailability::Unknown,thermal=MetricAvailability::Unknown,gpu=MetricAvailability::Unknown;uint32_t cpu_pressure=0,memory_pressure=0,thermal_pressure=0;bool power_save=false;};
enum class TechnologyProfile:uint8_t{Automatic,Advanced,Expert};
class TechnologyCenter final{TechnologyProfile profile_=TechnologyProfile::Automatic;TechnologySnapshot snapshot_{};public:void set_profile(TechnologyProfile p)noexcept{profile_=p;}[[nodiscard]] TechnologyProfile profile()const noexcept{return profile_;}void update(TechnologySnapshot s)noexcept{snapshot_=s;}[[nodiscard]] const TechnologySnapshot& snapshot()const noexcept{return snapshot_;}[[nodiscard]] bool may_show_gpu_utilization()const noexcept{return false;}};
}
