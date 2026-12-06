#pragma once
#include <cstdint>
namespace postlain::product {
enum class StorageBackend:uint8_t{Unavailable,DirectAllFiles,SafTree};
struct StorageAccess{bool all_files=false;bool saf_tree=false;};
[[nodiscard]] constexpr StorageBackend choose_storage_backend(StorageAccess a)noexcept{return a.all_files?StorageBackend::DirectAllFiles:(a.saf_tree?StorageBackend::SafTree:StorageBackend::Unavailable);}
}
