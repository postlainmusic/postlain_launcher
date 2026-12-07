#include "product/application/module_manager.hpp"
int main(){
 using namespace postlain::product;ModuleManager m;
 if(!m.upsert({"core.ext",2,ModuleState::Installed,true}))return 1;
 if(m.transition("core.ext",ModuleState::Available))return 2;
 if(!m.transition("core.ext",ModuleState::Active))return 3;
 if(!m.transition("core.ext",ModuleState::Suspended))return 4;
 if(!m.transition("core.ext",ModuleState::Installed))return 5;
 if(!m.transition("core.ext",ModuleState::Failed))return 6;
 if(m.transition("core.ext",ModuleState::Active))return 7;
 if(!m.transition("core.ext",ModuleState::Installed))return 8;
 if(!m.transition("core.ext",ModuleState::Active))return 9;
 if(!m.mark_rollback("core.ext",false))return 10;
 if(!m.transition("core.ext",ModuleState::Failed))return 11;
 if(m.transition("core.ext",ModuleState::Installed))return 12;
 return 0;
}
