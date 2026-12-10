#include "product/application/module_manager.hpp"
int main(){
 using namespace postlain::product;ModuleManager m;
 if(!m.upsert({"core.ext",2,ModuleState::Installed,true,0x3,0x4,{1024,2048,4096,100,100,10},0,1,0,0}))return 1;
 if(m.compatible("core.ext",0x1))return 13;
 if(!m.compatible("core.ext",0x3))return 14;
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
 if(!m.mark_rollback("core.ext",true))return 15;
 if(!m.transition("core.ext",ModuleState::Installed))return 16;
 if(!m.transition("core.ext",ModuleState::Active))return 17;
 if(!m.commit_generation("core.ext")||m.modules()[0].last_known_good_generation!=1)return 22;
 if(!m.mark_rollback("core.ext",true))return 23;
 if(!m.record_boot_failure("core.ext")||!m.record_boot_failure("core.ext")||!m.record_boot_failure("core.ext"))return 18;
 if(m.modules()[0].state!=ModuleState::Quarantined)return 19;
 if(!m.restore_last_known_good("core.ext")||m.modules()[0].generation!=1)return 20;
 if(!m.mark_healthy("core.ext")||m.modules()[0].crash_count!=0)return 21;
 return 0;
}
