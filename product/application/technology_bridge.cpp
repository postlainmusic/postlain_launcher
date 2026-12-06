#include "product/application/technology_bridge.hpp"
#include <algorithm>
namespace postlain::product {
TechnologySnapshot technology_from(const plp_device_info&d,const plp_resource_signal*s,bool power)noexcept{
 TechnologySnapshot o{};o.cpu=d.cpu_logical_count?MetricAvailability::Available:MetricAvailability::Unknown;o.memory=d.physical_memory_bytes?MetricAvailability::Available:MetricAvailability::Unknown;o.gpu=d.gpu_api_major?MetricAvailability::Available:MetricAvailability::Unknown;o.power_save=power;
 if(s){o.cpu_pressure=std::min(s->cpu_pressure,1000u);o.memory_pressure=std::min(s->memory_pressure,1000u);o.thermal_pressure=std::min(s->thermal_pressure,1000u);o.thermal=MetricAvailability::Available;}
 return o;
}
}
