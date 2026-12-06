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
size_t GameHub::total(const ContentLibrary&lib,const InstalledLibrary&installed)const noexcept{return games(lib).size()+installed.entries().size();}
QuickGame GameHub::quick_play(const ContentLibrary&lib,const InstalledLibrary&installed)const noexcept{const auto*c=quick_play(lib);const auto*i=installed.continue_game();if(i&&(!c||i->opened_seq>=c->opened_seq))return{GameSource::InstalledPackage,nullptr,i};if(c)return{GameSource::GrantedContent,c,nullptr};if(!installed.entries().empty())return{GameSource::InstalledPackage,nullptr,&installed.entries().back()};return{};}
const LibraryEntry* GameHub::at(const ContentLibrary& lib,size_t ordinal) const noexcept {
    const auto ids=games(lib);return ordinal<ids.size()?&lib.entries()[ids[ordinal]]:nullptr;
}
} // namespace postlain::product
