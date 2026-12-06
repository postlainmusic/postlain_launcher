#include "product/application/discovery.hpp"
int main(){using namespace postlain::product;AppDiscovery d;if(!d.propose({"com.game","Game"}))return 1;if(d.propose({"com.game","Again"}))return 2;if(!d.decide("com.game",true))return 3;return d.items()[0].decision==DiscoveryDecision::Accepted?0:4;}
