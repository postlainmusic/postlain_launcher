#include "product/application/installed_library.hpp"
#include <new>
#include <algorithm>
namespace postlain::product {
plf_status InstalledLibrary::add(std::string p,std::string l)noexcept{if(p.empty()||l.empty()||p.size()>255||l.size()>128)return PLF_INVALID_ARGUMENT;for(const auto&e:entries_)if(e.package_name==p)return PLF_ALREADY_EXISTS;if(entries_.size()>=kMax)return PLF_QUEUE_FULL;try{entries_.push_back({std::move(p),std::move(l),0});}catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}return PLF_OK;}
plf_status InstalledLibrary::remove(const std::string&p)noexcept{for(auto i=entries_.begin();i!=entries_.end();++i)if(i->package_name==p){entries_.erase(i);return PLF_OK;}return PLF_NOT_FOUND;}
plf_status InstalledLibrary::mark_opened(const std::string& package) noexcept {
    auto i = std::find_if(entries_.begin(), entries_.end(), [&](const InstalledEntry& item) {
        return item.package_name == package;
    });
    if (i == entries_.end()) return PLF_NOT_FOUND;
    i->opened_seq = ++seq_;
    std::rotate(entries_.begin(), i, i + 1);
    return PLF_OK;
}
const InstalledEntry* InstalledLibrary::continue_game()const noexcept{const InstalledEntry*b=nullptr;for(const auto&e:entries_)if(e.opened_seq&&(!b||e.opened_seq>b->opened_seq))b=&e;return b;}
}
