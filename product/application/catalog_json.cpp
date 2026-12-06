#include "product/application/catalog_json.hpp"
#include "product/application/catalog_wire.hpp"
#include <cctype>
#include <charconv>
namespace postlain::product {
namespace {
struct Cursor{std::string_view s;size_t p=0;void ws(){while(p<s.size()&&std::isspace(static_cast<unsigned char>(s[p])))++p;}bool ch(char c){ws();if(p>=s.size()||s[p]!=c)return false;++p;return true;}};
bool str(Cursor&c,std::string&out){c.ws();if(c.p>=c.s.size()||c.s[c.p++]!='"')return false;out.clear();while(c.p<c.s.size()){char x=c.s[c.p++];if(x=='"')return true;if(x=='\\'||static_cast<unsigned char>(x)<0x20||out.size()>=4096)return false;out.push_back(x);}return false;}
bool num(Cursor&c,uint64_t&v){c.ws();size_t b=c.p;while(c.p<c.s.size()&&std::isdigit(static_cast<unsigned char>(c.s[c.p])))++c.p;if(b==c.p)return false;auto x=c.s.substr(b,c.p-b);auto r=std::from_chars(x.data(),x.data()+x.size(),v);return r.ec==std::errc{}&&r.ptr==x.data()+x.size();}
}
plf_status decode_catalog_json(std::string_view input,CatalogManifest&out)noexcept{try{
 if(input.empty()||input.size()>262144)return PLF_INVALID_ARGUMENT;Cursor c{input};if(!c.ch('['))return PLF_INVALID_ARGUMENT;CatalogManifest next;size_t count=0;c.ws();if(c.ch(']')){out=std::move(next);return PLF_OK;}
 for(;;){if(++count>PFED_MAX_PACKAGES||!c.ch('{'))return PLF_INVALID_ARGUMENT;CatalogEntry e;uint64_t kind=0,channel=0;bool id=false,issuer=false,key=false,dir=false,ver=false,size=false,digest=false,abi=false,k=false,ch=false,caps=false,brand=false,sig=false;
  for(;;){std::string n;if(!str(c,n)||!c.ch(':'))return PLF_INVALID_ARGUMENT;
   if(n=="id"){id=str(c,e.artifact.id);}else if(n=="issuer"){issuer=str(c,e.issuer);}else if(n=="object_key"){key=str(c,e.artifact.object_key);}else if(n=="target_directory"){dir=str(c,e.artifact.target_directory);}
   else if(n=="version"){ver=num(c,e.artifact.version);}else if(n=="byte_size"){size=num(c,e.artifact.byte_size);}else if(n=="digest"){digest=num(c,e.artifact.digest);}else if(n=="minimum_abi"){abi=num(c,e.artifact.minimum_abi);}
   else if(n=="kind"){k=num(c,kind);}else if(n=="channel"){ch=num(c,channel);}else if(n=="capabilities"){caps=num(c,e.capabilities);}else if(n=="protected_brand_id"){brand=num(c,e.protected_brand_id);}
   else if(n=="signature"){std::string v;sig=str(c,v);e.signature.assign(v.begin(),v.end());}else return PLF_INVALID_ARGUMENT;
   c.ws();if(c.ch('}'))break;if(!c.ch(','))return PLF_INVALID_ARGUMENT;
  }
  if(!(id&&issuer&&key&&dir&&ver&&size&&digest&&abi&&k&&ch&&caps&&brand&&sig)||kind>2||channel<PFED_CHANNEL_STABLE||channel>PFED_CHANNEL_EXPERIMENTAL)return PLF_INVALID_ARGUMENT;
  e.artifact.kind=static_cast<ArtifactKind>(kind);e.channel=static_cast<uint32_t>(channel);auto st=next.add(std::move(e));if(st!=PLF_OK)return st;c.ws();if(c.ch(']'))break;if(!c.ch(','))return PLF_INVALID_ARGUMENT;
 }c.ws();if(c.p!=c.s.size())return PLF_INVALID_ARGUMENT;out=std::move(next);return PLF_OK;
 }catch(...){return PLF_OUT_OF_MEMORY;}}
}
