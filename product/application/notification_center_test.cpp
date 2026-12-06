#include "product/application/notification_center.hpp"
#define C(x) do{if(!(x))return __LINE__;}while(0)
int main(){using namespace postlain::product;NotificationCenter c;c.push({1,"A","B",NoticePriority::Urgent,false});C(c.items().size()==1);C(c.should_interrupt(c.items()[0],false));C(!c.should_interrupt(c.items()[0],true));c.set_quiet(true);C(!c.should_interrupt(c.items()[0],false));C(c.mark_read(1)&&c.items()[0].read);c.push({1,"X","Y",NoticePriority::Normal,false});C(c.items().size()==1&&c.items()[0].title=="X");return 0;}
