#include "product/application/catalog_canonical.hpp"
namespace postlain::product {
static void field(std::string&out,const char*k,const std::string&v){out+=k;out+='=';out+=std::to_string(v.size());out+=':';out+=v;out+='\n';}
static void number(std::string&out,const char*k,uint64_t v){out+=k;out+='=';out+=std::to_string(v);out+='\n';}
std::string canonical_catalog_entry(const CatalogEntry&e){std::string o;o.reserve(512);o+="POSTLAIN-CATALOG-ENTRY-V1\n";field(o,"id",e.artifact.id);field(o,"issuer",e.issuer);field(o,"object_key",e.artifact.object_key);field(o,"target_directory",e.artifact.target_directory);number(o,"version",e.artifact.version);number(o,"byte_size",e.artifact.byte_size);number(o,"digest",e.artifact.digest);field(o,"sha256",e.artifact.sha256);number(o,"minimum_abi",e.artifact.minimum_abi);number(o,"kind",static_cast<uint8_t>(e.artifact.kind));number(o,"channel",e.channel);number(o,"capabilities",e.capabilities);number(o,"protected_brand_id",e.protected_brand_id);return o;}
}
