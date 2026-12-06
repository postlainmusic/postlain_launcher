#include "product/application/catalog_json.hpp"
int main(){using namespace postlain::product;CatalogManifest m;
 const char* ok="[{\"id\":\"x\",\"issuer\":\"postlain\",\"object_key\":\"m/x\",\"target_directory\":\"Modules\",\"version\":2,\"byte_size\":10,\"digest\":9,\"minimum_abi\":1,\"kind\":1,\"channel\":1,\"capabilities\":0,\"protected_brand_id\":0,\"signature\":\"sig\"}]";
 if(decode_catalog_json(ok,m)!=PLF_OK||!m.find("x"))return 1;
 CatalogManifest bad;if(decode_catalog_json("[{\"id\":\"x\",\"unknown\":1}]",bad)==PLF_OK)return 2;
 if(decode_catalog_json("{}",bad)==PLF_OK)return 3;return 0;}
