#include "product/application/universal_search.hpp"
#include <cstdlib>
#include <iostream>
using namespace postlain::product;
#define CHECK(x) do{if(!(x)){std::cerr<<"CHECK failed: "<<#x<<" line "<<__LINE__<<"\n";return EXIT_FAILURE;}}while(0)
int main(){
 ContentLibrary lib;
 CHECK(lib.add("content://games/one","Nebula Racer","application/vnd.android.package-archive")==PLF_OK);
 CHECK(lib.add("content://docs/two","Project Notes","text/plain")==PLF_OK);
 UniversalSearch search;
 for(size_t i=0;i<UniversalSearch::destination_count;++i){
   auto matches=search.query(UniversalSearch::destinations[i],lib,Mode::Console);
   bool found=false;
   for(const auto& result:matches)if(result.kind==SearchKind::Action&&UniversalSearch::route(result.index)==i+1)found=true;
   CHECK(found);
 }
 CHECK(UniversalSearch::route(8)==0);
 CHECK(UniversalSearch::route(SIZE_MAX)==0);
 auto r=search.query("nebula",lib,Mode::Personal);CHECK(r.size()==1&&r[0].kind==SearchKind::Content&&r[0].label=="Nebula Racer");
 r=search.query("contrast",lib,Mode::Personal);CHECK(r.size()==1&&r[0].kind==SearchKind::Setting);
 r=search.query("technology",lib,Mode::Console);CHECK(r.size()==1&&r[0].kind==SearchKind::Action&&r[0].index==2);
 r=search.query("",lib,Mode::Personal);CHECK(r.size()<=UniversalSearch::kMaxResults);
 std::cout<<"Universal search contract PASS\n";return EXIT_SUCCESS;
}
