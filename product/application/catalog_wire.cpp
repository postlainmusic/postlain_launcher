#include "product/application/catalog_wire.hpp"
#include <charconv>
namespace postlain::product {
static bool take(std::string_view&in,std::string_view key,std::string_view&v){if(!in.starts_with(key))return false;in.remove_prefix(key.size());auto p=in.find('\n');if(p==std::string_view::npos)return false;v=in.substr(0,p);in.remove_prefix(p+1);return true;}
static bool u64(std::string_view s,uint64_t&v){auto r=std::from_chars(s.data(),s.data()+s.size(),v);return r.ec==std::errc{}&&r.ptr==s.data()+s.size();}
plf_status decode_catalog_record(std::string_view in,CatalogEntry&out)noexcept{try{
 constexpr std::string_view header="POSTLAIN-CATALOG-WIRE-V1\n";if(!in.starts_with(header))return PLF_INVALID_ARGUMENT;in.remove_prefix(header.size());
 std::string_view id,issuer,key,dir,version,size,digest,sha256,abi,kind,channel,caps,brand,sig;
 if(!take(in,"id=",id)||!take(in,"issuer=",issuer)||!take(in,"object_key=",key)||!take(in,"target_directory=",dir)||!take(in,"version=",version)||!take(in,"byte_size=",size)||!take(in,"digest=",digest)||!take(in,"sha256=",sha256)||!take(in,"minimum_abi=",abi)||!take(in,"kind=",kind)||!take(in,"channel=",channel)||!take(in,"capabilities=",caps)||!take(in,"protected_brand_id=",brand)||!take(in,"signature=",sig)||!in.empty())return PLF_INVALID_ARGUMENT;
 uint64_t v=0,sz=0,dg=0,ma=0,k=0,ch=0,ca=0,br=0;if(!u64(version,v)||!u64(size,sz)||!u64(digest,dg)||!u64(abi,ma)||!u64(kind,k)||!u64(channel,ch)||!u64(caps,ca)||!u64(brand,br)||k>2||ch<PFED_CHANNEL_STABLE||ch>PFED_CHANNEL_EXPERIMENTAL||sig.empty())return PLF_INVALID_ARGUMENT;
 if(sha256.size()!=64||sha256.find_first_not_of("0123456789abcdef")!=std::string_view::npos)return PLF_INVALID_ARGUMENT;
 CatalogEntry n;n.artifact.id=std::string(id);n.artifact.object_key=std::string(key);n.artifact.target_directory=std::string(dir);n.artifact.version=v;n.artifact.byte_size=sz;n.artifact.digest=dg;n.artifact.sha256=std::string(sha256);n.artifact.minimum_abi=ma;n.artifact.kind=static_cast<ArtifactKind>(k);n.channel=static_cast<uint32_t>(ch);n.capabilities=ca;n.protected_brand_id=br;n.issuer=std::string(issuer);n.signature.assign(sig.begin(),sig.end());out=std::move(n);return PLF_OK;
 }catch(...){return PLF_OUT_OF_MEMORY;}}
}
