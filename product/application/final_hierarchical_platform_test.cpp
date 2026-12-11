#include "product/application/native_application_host.hpp"
#include "product/application/module_manifest_v2.hpp"
#include "product/application/security_policy.hpp"
#include <cassert>
using namespace postlain::product;
int main(){
 ApplicationPlatform p;
 assert(p.composition().expose({"module.A","slot.child","ui.component",1,0,ExtensionCardinality::Multiple})==PLF_OK);
 assert(p.composition().mount({"module.B","slot.child","component.B",1,0,1})==PLF_OK);
 assert(p.composition().expose({"module.B","slot.provider","provider",1,0,ExtensionCardinality::Multiple})==PLF_OK);
 assert(p.composition().mount({"module.C","slot.provider","provider.C",1,0,1})==PLF_OK);
 [[maybe_unused]] int service=1;assert(p.composition().publish({"module.B","service.search",1,3,&service})==PLF_OK);
 ServiceLoan loan{};assert(p.composition().acquire("module.C","service.search",1,0,loan)==PLF_OK);
 assert(p.messages().send({0,0,ModuleMessageKind::Command,"module.A","module.B","focus",""})==PLF_OK);
 assert(p.routes().publish({"module.B","search://",1,0})==PLF_OK);
 assert(p.budgets().assign("module.A","",{1000,1000,1000,1000,1000,1000,16000})==PLF_OK);
 assert(p.budgets().assign("module.B","module.A",{500,500,500,500,500,500,16000})==PLF_OK);
 assert(p.hot_swap().begin("module.B",1,2,true)==PLF_OK);
 assert(p.hot_swap().staged()==PLF_OK&&p.hot_swap().mounted()==PLF_OK&&p.hot_swap().commit()==PLF_OK);
 assert(p.composition().release(loan.handle)==PLF_OK);
 return 0;
}