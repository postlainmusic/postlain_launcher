#include "product/application/technology_bridge.hpp"
int main(){using namespace postlain::product;plp_device_info d{};d.cpu_logical_count=8;d.physical_memory_bytes=8ull<<30;plp_resource_signal s{};s.cpu_pressure=1200;s.memory_pressure=200;s.thermal_pressure=300;auto t=technology_from(d,&s,true);return t.cpu!=MetricAvailability::Available||t.cpu_pressure!=1000||!t.power_save?1:0;}
