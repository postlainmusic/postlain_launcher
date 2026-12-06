#include "product/application/catalog_manifest.hpp"
int main(){using namespace postlain::product;CatalogManifest c;CatalogEntry e;e.artifact={"theme","themes/theme","Themes",1,10,2,1,ArtifactKind::Data};e.channel=PFED_CHANNEL_STABLE;e.issuer="postlain";e.signed_payload={1,2,3};if(c.add(e)!=PLF_OK)return 1;if(c.add(e)!=PLF_ALREADY_EXISTS)return 2;return c.find("theme")?0:3;}
