#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
struct InstalledEntry{std::string package_name,label;uint64_t opened_seq=0;};
class InstalledLibrary final{static constexpr size_t kMax=256;std::vector<InstalledEntry> entries_;uint64_t seq_=0;public:[[nodiscard]] plf_status add(std::string package_name,std::string label)noexcept;[[nodiscard]] plf_status remove(const std::string&)noexcept;[[nodiscard]] plf_status mark_opened(const std::string&)noexcept;[[nodiscard]] const InstalledEntry* continue_game()const noexcept;[[nodiscard]] const std::vector<InstalledEntry>& entries()const noexcept{return entries_;}};
}
