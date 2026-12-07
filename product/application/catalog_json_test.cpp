#include "product/application/catalog_json.hpp"
#include <string>
int main(){
 using namespace postlain::product;CatalogManifest manifest;
 const char* valid="[{\"id\":\"x\",\"issuer\":\"postlain\",\"object_key\":\"m/x\",\"target_directory\":\"Modules\",\"version\":2,\"byte_size\":10,\"digest\":9,\"sha256\":\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\",\"minimum_abi\":1,\"kind\":1,\"channel\":1,\"capabilities\":0,\"protected_brand_id\":0,\"signature\":\"sig\"}]";
 if(decode_catalog_json(valid,manifest)!=PLF_OK||!manifest.find("x"))return 1;
 CatalogManifest bad;
 if(decode_catalog_json("[{\"id\":\"x\",\"unknown\":1}]",bad)==PLF_OK)return 2;
 if(decode_catalog_json("{}",bad)==PLF_OK)return 3;
 const char* duplicate="[{\"id\":\"x\",\"id\":\"y\",\"issuer\":\"postlain\",\"object_key\":\"m/x\",\"target_directory\":\"Modules\",\"version\":2,\"byte_size\":10,\"digest\":9,\"sha256\":\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\",\"minimum_abi\":1,\"kind\":1,\"channel\":1,\"capabilities\":0,\"protected_brand_id\":0,\"signature\":\"sig\"}]";
 if(decode_catalog_json(duplicate,bad)==PLF_OK)return 4;
 std::string oversized(262145,' ');
 if(decode_catalog_json(oversized,bad)==PLF_OK)return 5;
 if(decode_catalog_json(std::string(valid)+" trailing",bad)==PLF_OK)return 6;
 return 0;
}