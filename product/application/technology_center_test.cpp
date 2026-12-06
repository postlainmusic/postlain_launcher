#include "product/application/technology_center.hpp"
int main(){using namespace postlain::product;TechnologyCenter c;if(c.may_show_gpu_utilization())return 1;TechnologySnapshot s{};s.cpu=MetricAvailability::Available;s.cpu_pressure=300;c.update(s);if(c.snapshot().cpu_pressure!=300)return 2;c.set_profile(TechnologyProfile::Expert);return c.profile()==TechnologyProfile::Expert?0:3;}
