#include "product/application/module_bus.hpp"
#include "product/application/hot_composition.hpp"
#include <cassert>
using namespace postlain::product;
int main(){ModuleBus b;assert(b.send({0,0,ModuleMessageKind::Command,"home","search","search.focus",""})==PLF_OK);ModuleMessage m{};assert(b.receive("search",m)&&m.topic=="search.focus");RouteRegistry r;assert(r.publish({"home","home://",1,0})==PLF_OK);assert(r.publish({"game","game://",1,0})==PLF_OK);assert(r.resolve("game://42")->owner=="game");HotComposition h;assert(h.begin("search",1,2,true)==PLF_OK);assert(h.staged()==PLF_OK);assert(h.mounted()==PLF_OK);assert(h.commit()==PLF_OK);return 0;}
