#pragma once
#include <string_view>
#include "product/application/catalog_manifest.hpp"
namespace postlain::product {
/* Strict line-oriented transport envelope. JSON is decoded by the Android edge
 * adapter into this canonical field set; Product never trusts arbitrary JSON. */
[[nodiscard]] plf_status decode_catalog_record(std::string_view,CatalogEntry&) noexcept;
}
