#include "product/application/distribution_layout.hpp"
namespace postlain::product {const DistributionPath* distribution_path(std::string_view n)noexcept{for(const auto&p:kDistributionPaths)if(p.name==n)return &p;return nullptr;}}
