#include "product/application/module_manager.hpp"
int main(){using namespace postlain::product;ModuleManager m;if(!m.upsert({"core.ext",2,ModuleState::Installed,true}))return 1;if(!m.transition("core.ext",ModuleState::Active))return 2;if(!m.transition("core.ext",ModuleState::Failed))return 3;if(m.transition("core.ext",ModuleState::Active))return 4;return 0;}
