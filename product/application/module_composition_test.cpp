#include "product/application/module_composition.hpp"
#include <cassert>
using namespace postlain::product;
int main(){ModuleComposition c;int search=7,game=9;
 assert(c.expose({"home","home.search","ui.search",1,0,ExtensionCardinality::Single})==PLF_OK);
 assert(c.mount({"search","home.search","search.box",1,0,10})==PLF_OK);
 assert(c.expose({"search","search.providers","search.provider",1,0,ExtensionCardinality::Multiple})==PLF_OK);
 assert(c.mount({"game-search","search.providers","games",1,0,20})==PLF_OK);
 assert(c.mount({"media-search","search.providers","media",1,0,10})==PLF_OK);
 assert(c.mounted("search.providers").size()==2);
 assert(c.publish({"search","postlain.search",1,2,&search})==PLF_OK);
 assert(c.publish({"game-search","postlain.game.search",1,0,&game})==PLF_OK);
 ServiceLoan loan{};assert(c.acquire("home","postlain.search",1,1,loan)==PLF_OK&&loan.instance==&search);
 assert(!c.can_unload("search"));assert(c.release(loan.handle)==PLF_OK);
 assert(c.unmount("search","home.search")==PLF_OK);
 assert(c.unmount("game-search","search.providers")==PLF_OK);assert(c.unmount("media-search","search.providers")==PLF_OK);
 assert(c.retract("search","search.providers")==PLF_OK);assert(c.can_unload("search"));
 return 0;}
