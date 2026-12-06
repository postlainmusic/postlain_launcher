#include "product/application/update_policy.hpp"
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int main(){using namespace postlain::product;UpdatePolicy p;pfed_package x{};x.channel=PFED_CHANNEL_STABLE;CHECK(p.accepts(x));p.set(UpdateChannel::Beta);CHECK(!p.accepts(x));x.channel=PFED_CHANNEL_BETA;CHECK(p.accepts(x));pfed_install_plan out{};pfed_trust t{};t.struct_size=sizeof(t);CHECK(p.plan(nullptr,t,{"x",1},0,1,out)==PLF_INVALID_STATE);return 0;}
