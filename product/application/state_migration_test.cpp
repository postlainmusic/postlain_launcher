#include "product/application/state_migration.hpp"
#include <cstdio>
#define C(x) do{if(!(x))return __LINE__;}while(0)
int main(){using namespace postlain::product;std::string durable="old";uint32_t schema=1;StateMigration m;
 C(m.begin({1,2,9})==PLF_OK);C(m.stage("new")==PLF_OK);C(m.validate(false)!=PLF_OK);C(durable=="old"&&schema==1&&!m.pending());
 C(m.begin({1,2,10})==PLF_OK);C(m.stage("new")==PLF_OK);C(m.validate(true)==PLF_OK);C(m.commit(durable,schema)==PLF_OK);C(durable=="new"&&schema==2&&!m.pending());
 C(m.begin({2,1,11})!=PLF_OK);
 const std::string path="postlain-state-migration-test.bin";std::remove(path.c_str());std::remove((path+".previous").c_str());
 C(m.begin({2,3,12})==PLF_OK);C(m.stage("durable")==PLF_OK);C(m.validate(true)==PLF_OK);C(m.commit_durable(path)==PLF_OK);
 std::string loaded;uint32_t loadedSchema=0;uint64_t generation=0;C(StateMigration::load_durable(path,loaded,loadedSchema,generation)==PLF_OK);C(loaded=="durable"&&loadedSchema==3&&generation==12);
 std::remove(path.c_str());std::remove((path+".previous").c_str());return 0;}
