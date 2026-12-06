#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
#include "framework/ecosystem/abi/postlain_ecosystem_distribution.h"
#include "product/application/distribution_runtime.hpp"
namespace postlain::product {
struct CatalogEntry{
 ArtifactSpec artifact;
 uint32_t channel=0;
 uint64_t capabilities=0,protected_brand_id=0;
 std::string issuer;
 std::vector<uint8_t> signed_payload; // canonical bytes passed to trust verifier\n std::vector<uint8_t> signature;      // detached signature carried by transport/provider
};
class CatalogManifest final{
 static constexpr size_t kMax=PFED_MAX_PACKAGES;
 std::vector<CatalogEntry> entries_;
public:
 [[nodiscard]] plf_status add(CatalogEntry) noexcept;
 [[nodiscard]] const CatalogEntry* find(const std::string&)const noexcept;
 [[nodiscard]] plf_status register_with(pfed_catalog*,const pfed_trust&)const noexcept;
 [[nodiscard]] const std::vector<CatalogEntry>& entries()const noexcept{return entries_;}
};
}
