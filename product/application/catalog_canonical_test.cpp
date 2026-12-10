#include "product/application/catalog_canonical.hpp"
int main(){
 using namespace postlain::product;
 CatalogEntry e;
 e.artifact={};e.artifact.id="x";e.artifact.object_key="a/b";e.artifact.target_directory="Themes";e.artifact.version=7;e.artifact.byte_size=99;e.artifact.digest=42;e.artifact.minimum_abi=1;e.artifact.kind=ArtifactKind::Data;e.artifact.sha256="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 e.channel=1;
 e.issuer="postlain";
 auto a=canonical_catalog_entry(e),b=canonical_catalog_entry(e);
 if(a!=b||a.find("POSTLAIN-CATALOG-ENTRY-V1\n")!=0)return 1;
 e.artifact.version=8;
 return canonical_catalog_entry(e)==a?2:0;
}
