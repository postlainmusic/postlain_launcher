#include "product/application/content_library.hpp"
#include <string>
int main(){
 using namespace postlain::product;
 ContentLibrary a;
 if(a.add("content://library/game","Game","application/vnd.android.package-archive")!=PLF_OK)return 1;
 if(a.set_metadata("content://library/game","Android","Favorites","content://art/game","com.example.game")!=PLF_OK)return 2;
 if(a.set_resume_position("content://library/game",4242)!=PLF_OK)return 3;
 if(a.mark_opened("content://library/game")!=PLF_OK)return 4;
 const auto wire=a.serialize();if(wire.rfind("PLIB2\n",0)!=0)return 5;
 ContentLibrary b;if(b.deserialize(wire)!=PLF_OK||b.size()!=1)return 6;
 const auto&e=b.entries()[0];if(e.platform!="Android"||e.collection!="Favorites"||e.artwork_uri!="content://art/game"||e.launch_target!="com.example.game"||e.resume_position_ms!=4242||e.opened_seq!=1)return 7;
 ContentLibrary legacy;if(legacy.deserialize("PLIB1\ncontent://legacy/file\tLegacy\ttext/plain\t7\n")!=PLF_OK)return 8;
 if(legacy.entries()[0].title!="Legacy"||legacy.entries()[0].opened_seq!=7||!legacy.entries()[0].platform.empty())return 9;
 const auto before=b.serialize();if(b.deserialize("PLIB2\nbroken\n")!=PLF_INVALID_ARGUMENT)return 10;
 return b.serialize()==before?0:11;
}
