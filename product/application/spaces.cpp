#include "product/application/spaces.hpp"
#include <new>
namespace postlain::product {
namespace {
template<class P> std::vector<size_t> select(const ContentLibrary& lib,P pred) noexcept {std::vector<size_t> out;try{const auto& all=lib.entries();out.reserve(all.size());for(size_t i=all.size();i-- >0;)if(pred(all[i]))out.push_back(i);}catch(const std::bad_alloc&){out.clear();}return out;}
template<class P> const LibraryEntry* recent(const ContentLibrary& lib,P pred) noexcept {const LibraryEntry* best=nullptr;for(const auto& e:lib.entries())if(pred(e)&&e.opened_seq&&(!best||e.opened_seq>best->opened_seq))best=&e;return best;}
const LibraryEntry* find(const ContentLibrary&lib,std::string_view uri)noexcept{for(const auto&e:lib.entries())if(e.uri==uri)return &e;return nullptr;}
}
std::vector<size_t> MediaCatalog::entries(const ContentLibrary& lib,MediaSpace s) const noexcept{return select(lib,[&](const LibraryEntry& e){return s==MediaSpace::Cinema?e.kind==ContentKind::Video:e.kind==ContentKind::Audio;});}
const LibraryEntry* MediaCatalog::resume(const ContentLibrary& lib,MediaSpace s) const noexcept{return recent(lib,[&](const LibraryEntry& e){return s==MediaSpace::Cinema?e.kind==ContentKind::Video:e.kind==ContentKind::Audio;});}
plf_status MediaCatalog::record_position(ContentLibrary&lib,SessionResume&resume,std::string_view uri,uint64_t pos,uint64_t seq)const noexcept{const auto*e=find(lib,uri);if(!e||(e->kind!=ContentKind::Video&&e->kind!=ContentKind::Audio))return PLF_NOT_FOUND;auto s=lib.set_resume_position(uri,pos);if(s!=PLF_OK)return s;resume.record(SessionKind::Media,std::string(uri),pos,seq);return PLF_OK;}
std::vector<size_t> ProductivityWorkspace::documents(const ContentLibrary& lib) const noexcept{return select(lib,[](const LibraryEntry& e){return e.kind==ContentKind::Document;});}
const LibraryEntry* ProductivityWorkspace::recent(const ContentLibrary& lib) const noexcept{return ::postlain::product::recent(lib,[](const LibraryEntry& e){return e.kind==ContentKind::Document;});}
plf_status ProductivityWorkspace::record_open(ContentLibrary&lib,SessionResume&resume,std::string_view uri,uint64_t seq)const noexcept{const auto*e=find(lib,uri);if(!e||e->kind!=ContentKind::Document)return PLF_NOT_FOUND;auto s=lib.mark_opened(uri);if(s!=PLF_OK)return s;resume.record(SessionKind::Workspace,std::string(uri),0,seq);return PLF_OK;}
} // namespace postlain::product
