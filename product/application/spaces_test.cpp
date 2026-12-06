#include "product/application/spaces.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int main(){using namespace postlain::product;ContentLibrary l;MediaCatalog m;ProductivityWorkspace w;
 CHECK(l.add("content://v/1","Film","video/mp4")==PLF_OK);CHECK(l.add("content://a/1","Song","audio/mpeg")==PLF_OK);CHECK(l.add("content://d/1","Notes","text/plain")==PLF_OK);
 CHECK(m.entries(l,MediaSpace::Cinema).size()==1);CHECK(m.entries(l,MediaSpace::Music).size()==1);CHECK(w.documents(l).size()==1);
 CHECK(!m.resume(l,MediaSpace::Cinema));CHECK(!w.recent(l));CHECK(l.mark_opened("content://d/1")==PLF_OK);CHECK(w.recent(l)&&w.recent(l)->title=="Notes");
 std::puts("product spaces contracts passed");return 0;}
