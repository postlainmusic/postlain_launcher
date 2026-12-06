#include "product/application/distribution_layout.hpp"
int main(){using namespace postlain::product;auto*m=distribution_path("Modules");auto*s=distribution_path("Saves");auto*u=distribution_path("Updates");if(!m||m->owner!=PayloadOwner::Cloudflare||!m->executable_payload)return 1;if(!s||s->owner!=PayloadOwner::Local)return 2;if(!u||u->owner!=PayloadOwner::Local)return 3;return 0;}
