#include "product/application/universal_hub.hpp"
#include <algorithm>
int main(){using namespace postlain::product;auto a=hub_actions({true,false,true,true});if(std::find(a.begin(),a.end(),HubAction::Notifications)!=a.end())return 1;if(std::find(a.begin(),a.end(),HubAction::Technology)==a.end())return 2;return 0;}
