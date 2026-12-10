#include "product/application/catalog_canonical.hpp"
int main(){
 using namespace postlain::product;
 CatalogEntry e;
 e.artifact={"x","a/b","Themes",7,99,42,1,ArtifactKind::Data,0,0,0,0,0,0,{},
     "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"};
 e.channel=1;
 e.issuer="postlain";
 auto a=canonical_catalog_entry(e),b=canonical_catalog_entry(e);
 if(a!=b||a.find("POSTLAIN-CATALOG-ENTRY-V1\n")!=0)return 1;
 e.artifact.version=8;
 return canonical_catalog_entry(e)==a?2:0;
}
