#include "product/application/state_migration.hpp"
#define C(x) do{if(!(x))return __LINE__;}while(0)
int main(){using namespace postlain::product;std::string durable="old";uint32_t schema=1;StateMigration m;
 C(m.begin({1,2,9})==PLF_OK);C(m.stage("new")==PLF_OK);C(m.validate(false)!=PLF_OK);C(durable=="old"&&schema==1&&!m.pending());
 C(m.begin({1,2,10})==PLF_OK);C(m.stage("new")==PLF_OK);C(m.validate(true)==PLF_OK);C(m.commit(durable,schema)==PLF_OK);C(durable=="new"&&schema==2&&!m.pending());
 C(m.begin({2,1,11})!=PLF_OK);return 0;}
