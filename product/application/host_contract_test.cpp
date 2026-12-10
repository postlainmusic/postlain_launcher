#include "product/application/action_registry.hpp"
#include "product/application/event_bus.hpp"
#define C(x) do{if(!(x))return __LINE__;}while(0)
int main(){using namespace postlain::product;ActionRegistry a(0x3);uint64_t h=0;C(a.request(HostAction::IdentityGoogleSignIn,0x4,10,h)==PLF_INCOMPATIBLE_SERVICE);C(a.request(HostAction::NavigationEnter,0x1,10,h)==PLF_OK);C(a.start(h)==PLF_OK);a.expire(9);C(a.result(h)->state==AsyncState::Running);a.expire(10);C(a.result(h)->state==AsyncState::TimedOut);EventBus b;EventRecord e{};b.publish(HostEvent::ControllerChanged,7);C(b.poll(e)&&e.event==HostEvent::ControllerChanged&&e.value==7);return 0;}
