#include "product/application/installed_library.hpp"
int main(){using namespace postlain::product;InstalledLibrary l;if(l.add("com.game","Game")!=PLF_OK)return 1;if(l.add("com.game","Game")!=PLF_ALREADY_EXISTS)return 2;if(l.mark_opened("com.game")!=PLF_OK)return 3;auto*e=l.continue_game();return e&&e->package_name=="com.game"?0:4;}
