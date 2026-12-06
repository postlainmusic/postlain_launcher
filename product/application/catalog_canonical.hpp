#pragma once
#include <string>
#include "product/application/catalog_manifest.hpp"
namespace postlain::product {
[[nodiscard]] std::string canonical_catalog_entry(const CatalogEntry&);
}
