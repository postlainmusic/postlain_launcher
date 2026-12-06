#include "product/application/gaming.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int main(){
 using namespace postlain::product;ContentLibrary lib;GameHub hub;
 CHECK(lib.add("content://game/one","Game One","application/vnd.android.package-archive")==PLF_OK);
 CHECK(lib.add("content://doc/one","Readme","text/plain")==PLF_OK);
 CHECK(hub.games(lib).size()==1);CHECK(hub.quick_play(lib)&&hub.quick_play(lib)->title=="Game One");
 CHECK(lib.mark_opened("content://game/one")==PLF_OK);CHECK(hub.quick_play(lib)->opened_seq>0);
 GamingOverlayPolicy p{};CHECK(p.availability()==OverlayAvailability::Unsupported);
 p.os_overlay_capability=true;CHECK(p.availability()==OverlayAvailability::Available);
 p.protected_content=true;CHECK(p.availability()==OverlayAvailability::Unsupported);
 std::puts("gaming contracts passed");InstalledLibrary installed;if(installed.add("pkg.game","Installed Game")!=PLF_OK)return 8;if(hub.total(lib,installed)<1)return 9;return 0;
}
