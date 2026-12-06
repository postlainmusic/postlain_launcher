#pragma once
#include <string_view>
#include "product/application/catalog_manifest.hpp"
namespace postlain::product {
/* Bounded JSON adapter for the first-party catalog envelope. Unknown fields are
 * rejected so transport cannot silently change the signed Product contract. */
[[nodiscard]] plf_status decode_catalog_json(std::string_view,CatalogManifest&) noexcept;
}
