#include "product/application/module_bus.hpp"
#include "product/application/hot_composition.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x);return 1;}}while(false)
using namespace postlain::product;
int main(){ModuleBus b;CHECK(b.send({0,0,ModuleMessageKind::Command,"home","search","search.focus",""})==PLF_OK);ModuleMessage m{};CHECK(b.receive("search",m)&&m.topic=="search.focus");RouteRegistry r;CHECK(r.publish({"home","home://",1,0})==PLF_OK);CHECK(r.publish({"game","game://",1,0})==PLF_OK);CHECK(r.resolve("game://42")->owner=="game");HotComposition h;CHECK(h.begin("search",1,2,true)==PLF_OK);CHECK(h.staged()==PLF_OK);CHECK(h.mounted()==PLF_OK);CHECK(h.commit()==PLF_OK);return 0;}
