#include "product/application/module_composition.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x);return 1;}}while(false)
using namespace postlain::product;
int main(){ModuleComposition c;int search=7,game=9;
 CHECK(c.expose({"home","home.search","ui.search",1,0,ExtensionCardinality::Single})==PLF_OK);
 CHECK(c.mount({"search","home.search","search.box",1,0,10})==PLF_OK);
 CHECK(c.expose({"search","search.providers","search.provider",1,0,ExtensionCardinality::Multiple})==PLF_OK);
 CHECK(c.mount({"game-search","search.providers","games",1,0,20})==PLF_OK);
 CHECK(c.mount({"media-search","search.providers","media",1,0,10})==PLF_OK);
 CHECK(c.mounted("search.providers").size()==2);
 CHECK(c.publish({"search","postlain.search",1,2,&search})==PLF_OK);
 CHECK(c.publish({"game-search","postlain.game.search",1,0,&game})==PLF_OK);
 ServiceLoan loan{};CHECK(c.acquire("home","postlain.search",1,1,loan)==PLF_OK&&loan.instance==&search);
 CHECK(!c.can_unload("search"));CHECK(c.release(loan.handle)==PLF_OK);
 CHECK(c.unmount("search","home.search")==PLF_OK);
 CHECK(c.unmount("game-search","search.providers")==PLF_OK);CHECK(c.unmount("media-search","search.providers")==PLF_OK);
 CHECK(c.retract("search","search.providers")==PLF_OK);CHECK(c.can_unload("search"));
 return 0;}
