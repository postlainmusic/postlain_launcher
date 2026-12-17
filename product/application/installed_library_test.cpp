#include "product/application/installed_library.hpp"
int main(){
    using namespace postlain::product;
    InstalledLibrary games;
    if(games.add("com.game","Game")!=PLF_OK)return 1;
    if(games.add("com.game","Game")!=PLF_ALREADY_EXISTS)return 2;
    if(games.mark_opened("com.game")!=PLF_OK)return 3;
    if(!games.continue_game()||games.continue_game()->package_name!="com.game")return 4;
    if(games.add("com.other","Other")!=PLF_OK||games.add("com.last","Last")!=PLF_OK)return 5;
    if(games.mark_opened("com.last")!=PLF_OK||games.entries()[0].package_name!="com.last")return 6;
    if(games.entries()[1].package_name!="com.game"||games.entries()[2].package_name!="com.other")return 7;
    if(games.mark_opened("missing")!=PLF_NOT_FOUND||games.continue_game()!=&games.entries().front())return 8;
    return 0;
}
