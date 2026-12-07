#include "product/application/catalog_manifest.hpp"
#include "product/application/catalog_canonical.hpp"
#include <new>
namespace postlain::product {
plf_status CatalogManifest::add(CatalogEntry e)noexcept{
 e.artifact.capabilities=e.capabilities;
 if(e.artifact.id.empty()||e.artifact.id.size()>PFED_MAX_NAME||e.issuer.empty()||e.signature.empty()||!e.artifact.version||!e.artifact.byte_size||!e.artifact.digest||
    e.artifact.sha256.size()!=64||e.artifact.sha256.find_first_not_of("0123456789abcdef")!=std::string::npos)return PLF_INVALID_ARGUMENT;
 try{auto canonical=canonical_catalog_entry(e);e.signed_payload.assign(canonical.begin(),canonical.end());}catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}
 for(const auto&x:entries_)if(x.artifact.id==e.artifact.id)return PLF_ALREADY_EXISTS;
 if(entries_.size()>=kMax)return PLF_QUEUE_FULL;
 try{entries_.push_back(std::move(e));}catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}return PLF_OK;
}
const CatalogEntry* CatalogManifest::find(const std::string&id)const noexcept{for(const auto&e:entries_)if(e.artifact.id==id)return &e;return nullptr;}
plf_status CatalogManifest::register_with(pfed_catalog*c,const pfed_trust&t)const noexcept{
 const auto*api=pfed_get_api(PFED_ABI_MAJOR,PFED_ABI_MINOR);if(!api||!c)return PLF_INVALID_ARGUMENT;
 for(const auto&e:entries_){
  pfed_package p{};p.struct_size=sizeof(p);p.kind=e.artifact.kind==ArtifactKind::Apk?PFED_TYPE_UPDATE:(e.artifact.kind==ArtifactKind::Executable?PFED_TYPE_EXTENSION:PFED_TYPE_THEME);
  p.channel=e.channel;p.id={e.artifact.id.data(),e.artifact.id.size()};p.issuer={e.issuer.data(),e.issuer.size()};p.version=e.artifact.version;p.minimum_abi=e.artifact.minimum_abi;p.capabilities=e.capabilities;p.protected_brand_id=e.protected_brand_id;p.byte_size=e.artifact.byte_size;p.hash=e.artifact.digest;p.signature={reinterpret_cast<const char*>(e.signature.data()),e.signature.size()};
  auto s=api->register_signed(c,&p,e.signed_payload.data(),e.signed_payload.size(),&t);if(s!=PLF_OK)return s;
 }return PLF_OK;
}
}
