#include "product/application/native_application_host.hpp"
#include "product/application/module_manifest_v2.hpp"
#include "product/application/security_policy.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x);return 1;}}while(false)
using namespace postlain::product;
int main(){
 ApplicationPlatform p;
 CHECK(p.composition().expose({"module.A","slot.child","ui.component",1,0,ExtensionCardinality::Multiple})==PLF_OK);
 CHECK(p.composition().mount({"module.B","slot.child","component.B",1,0,1})==PLF_OK);
 CHECK(p.composition().expose({"module.B","slot.provider","provider",1,0,ExtensionCardinality::Multiple})==PLF_OK);
 CHECK(p.composition().mount({"module.C","slot.provider","provider.C",1,0,1})==PLF_OK);
 [[maybe_unused]] int service=1;CHECK(p.composition().publish({"module.B","service.search",1,3,&service})==PLF_OK);
 ServiceLoan loan{};CHECK(p.composition().acquire("module.C","service.search",1,0,loan)==PLF_OK);
 CHECK(p.messages().send({0,0,ModuleMessageKind::Command,"module.A","module.B","focus",""})==PLF_OK);
 CHECK(p.routes().publish({"module.B","search://",1,0})==PLF_OK);
 CHECK(p.budgets().assign("module.A","",{1000,1000,1000,1000,1000,1000,16000})==PLF_OK);
 CHECK(p.budgets().assign("module.B","module.A",{500,500,500,500,500,500,16000})==PLF_OK);
 CHECK(p.hot_swap().begin("module.B",1,2,true)==PLF_OK);
 CHECK(p.hot_swap().staged()==PLF_OK&&p.hot_swap().mounted()==PLF_OK&&p.hot_swap().commit()==PLF_OK);
 CHECK(p.composition().release(loan.handle)==PLF_OK);
 return 0;
}