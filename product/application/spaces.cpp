#include "product/application/spaces.hpp"
#include <new>
namespace postlain::product {
namespace {
template<class P> std::vector<size_t> select(const ContentLibrary& lib,P pred) noexcept {
 std::vector<size_t> out;try{const auto& all=lib.entries();out.reserve(all.size());for(size_t i=all.size();i-- >0;)if(pred(all[i]))out.push_back(i);}catch(const std::bad_alloc&){out.clear();}return out;
}
template<class P> const LibraryEntry* recent(const ContentLibrary& lib,P pred) noexcept {
 const LibraryEntry* best=nullptr;for(const auto& e:lib.entries())if(pred(e)&&e.opened_seq&&(!best||e.opened_seq>best->opened_seq))best=&e;return best;
}
}
std::vector<size_t> MediaCatalog::entries(const ContentLibrary& lib,MediaSpace s) const noexcept {
 return select(lib,[&](const LibraryEntry& e){return s==MediaSpace::Cinema?e.kind==ContentKind::Video:e.kind==ContentKind::Audio;});
}
const LibraryEntry* MediaCatalog::resume(const ContentLibrary& lib,MediaSpace s) const noexcept {
 return recent(lib,[&](const LibraryEntry& e){return s==MediaSpace::Cinema?e.kind==ContentKind::Video:e.kind==ContentKind::Audio;});
}
std::vector<size_t> ProductivityWorkspace::documents(const ContentLibrary& lib) const noexcept {
 return select(lib,[](const LibraryEntry& e){return e.kind==ContentKind::Document;});
}
const LibraryEntry* ProductivityWorkspace::recent(const ContentLibrary& lib) const noexcept {
 return recent(lib,[](const LibraryEntry& e){return e.kind==ContentKind::Document;});
}
} // namespace postlain::product
