#include "product/application/gaming.hpp"
#include <new>
namespace postlain::product {
std::vector<size_t> GameHub::games(const ContentLibrary& lib) const noexcept {
    std::vector<size_t> out;
    try {
        const auto& all=lib.entries();out.reserve(all.size());
        for(size_t i=all.size();i-- >0;)if(all[i].kind==ContentKind::Game)out.push_back(i);
    } catch(const std::bad_alloc&) { out.clear(); }
    return out;
}
const LibraryEntry* GameHub::quick_play(const ContentLibrary& lib) const noexcept {
    const LibraryEntry* best=nullptr;
    for(const auto& e:lib.entries())if(e.kind==ContentKind::Game&&e.opened_seq&&(!best||e.opened_seq>best->opened_seq))best=&e;
    if(best)return best;
    for(auto it=lib.entries().rbegin();it!=lib.entries().rend();++it)if(it->kind==ContentKind::Game)return &*it;
    return nullptr;
}
const LibraryEntry* GameHub::at(const ContentLibrary& lib,size_t ordinal) const noexcept {
    const auto ids=games(lib);return ordinal<ids.size()?&lib.entries()[ids[ordinal]]:nullptr;
}
} // namespace postlain::product
