#include "product/application/catalog_manifest.hpp"
#include <cstring>
namespace {
plf_status verify(void*,const uint8_t* payload,size_t size,const pfed_package* p){
 if(!payload||size<64||!p||p->signature.size!=88||!p->signature.data)return PLF_INVALID_ARGUMENT;
 for(size_t i=0;i<p->signature.size;i++)if(p->signature.data[i]!='A')return PLF_INVALID_ARGUMENT;
 return PLF_OK;
}
}
int main(){
 using namespace postlain::product;
 CatalogManifest manifest;CatalogEntry e;
 e.artifact={};e.artifact.id="theme";e.artifact.object_key="themes/theme";e.artifact.target_directory="Themes";e.artifact.version=1;e.artifact.byte_size=10;e.artifact.digest=2;e.artifact.minimum_abi=1;e.artifact.kind=ArtifactKind::Data;e.artifact.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 e.channel=PFED_CHANNEL_STABLE;e.issuer="postlain";e.protected_brand_id=42;e.signature.assign(88,'A');
 if(manifest.add(e)!=PLF_OK)return 1;
 if(manifest.add(e)!=PLF_ALREADY_EXISTS)return 2;
 const auto* api=pfed_get_api(PFED_ABI_MAJOR,PFED_ABI_MINOR);if(!api)return 3;
 pfed_catalog* catalog=nullptr;if(api->create(42,&catalog)!=PLF_OK)return 4;
 pfed_trust trust{};trust.struct_size=sizeof(trust);trust.strict_signature=1;trust.owner_approval=1;trust.host_permission=1;trust.verify=verify;
 if(manifest.register_with(catalog,trust)!=PLF_OK)return 5;
 pfed_package found{};found.struct_size=sizeof(found);
 if(api->inspect(catalog,{"theme",5},&found)!=PLF_OK||found.signature.size!=88)return 6;
 if(api->destroy_checked(&catalog)!=PLF_OK)return 7;
 return 0;
}
