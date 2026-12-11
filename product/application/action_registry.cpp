#include "product/application/action_registry.hpp"
namespace postlain::product {
HostAction host_action_from_name(std::string_view n)noexcept{
 if(n=="host.identity.google_sign_in")return HostAction::IdentityGoogleSignIn;
 if(n=="host.open_url")return HostAction::OpenUrl;
 if(n=="host.permission.request")return HostAction::RequestPermission;
 if(n=="host.settings.open")return HostAction::OpenSettings;
 if(n=="host.update.install")return HostAction::InstallUpdate;
 if(n=="host.navigation.enter")return HostAction::NavigationEnter;
 if(n=="host.navigation.home")return HostAction::NavigationHome;
 if(n=="host.file.pick")return HostAction::FilePicker;
 if(n=="host.package.launch")return HostAction::PackageLaunch;
 if(n=="host.notification.post")return HostAction::NotificationPost;
 if(n=="host.audio.focus")return HostAction::AudioFocus;
 if(n=="host.haptic")return HostAction::Haptic;
 if(n=="host.secure_store")return HostAction::SecureStore;
 return static_cast<HostAction>(0);
}
uint64_t host_action_capability(HostAction a)noexcept{
 switch(a){
  case HostAction::IdentityGoogleSignIn:return 1ull<<0;
  case HostAction::OpenUrl:return 1ull<<1;
  case HostAction::RequestPermission:return 1ull<<2;
  case HostAction::OpenSettings:return 1ull<<3;
  case HostAction::InstallUpdate:return 1ull<<4;
  case HostAction::NavigationEnter:case HostAction::NavigationHome:return 1ull<<5;
  case HostAction::FilePicker:return 1ull<<34;
  case HostAction::PackageLaunch:return 1ull<<35;
  case HostAction::NotificationPost:return 1ull<<36;
  case HostAction::AudioFocus:return 1ull<<37;
  case HostAction::Haptic:return 1ull<<38;
  case HostAction::SecureStore:return 1ull<<25;
  default:return 0;
 }
}
plf_status ActionRegistry::request(HostAction a,uint64_t required,uint64_t deadline,uint64_t&handle)noexcept{
 if(!deadline)return PLF_INVALID_ARGUMENT;
 if((required&~capabilities_)!=0)return PLF_INCOMPATIBLE_SERVICE;
 size_t slot=count_;
 if(count_>=kMax){
  slot=kMax;
  for(size_t i=0;i<kMax;++i){
   const auto st=results_[i].state;
   if(st==AsyncState::Succeeded||st==AsyncState::Failed||st==AsyncState::Cancelled||st==AsyncState::TimedOut){slot=i;break;}
  }
  if(slot==kMax)return PLF_QUEUE_FULL;
 }
 const auto h=next_++;requests_[slot]={h,a,required,deadline};results_[slot]={h,AsyncState::Pending,PLF_OK};
 if(count_<kMax)++count_;
 handle=h;
 return PLF_OK;
}
plf_status ActionRegistry::start(uint64_t h)noexcept{for(size_t i=0;i<count_;++i)if(results_[i].handle==h){if(results_[i].state!=AsyncState::Pending)return PLF_INVALID_STATE;results_[i].state=AsyncState::Running;return PLF_OK;}return PLF_NOT_FOUND;}
plf_status ActionRegistry::complete(uint64_t h,plf_status st)noexcept{for(size_t i=0;i<count_;++i)if(results_[i].handle==h){if(results_[i].state!=AsyncState::Running)return PLF_INVALID_STATE;results_[i].status=st;results_[i].state=st==PLF_OK?AsyncState::Succeeded:AsyncState::Failed;return PLF_OK;}return PLF_NOT_FOUND;}
plf_status ActionRegistry::cancel(uint64_t h)noexcept{for(size_t i=0;i<count_;++i)if(results_[i].handle==h){if(results_[i].state!=AsyncState::Pending&&results_[i].state!=AsyncState::Running)return PLF_INVALID_STATE;results_[i].state=AsyncState::Cancelled;return PLF_OK;}return PLF_NOT_FOUND;}
void ActionRegistry::expire(uint64_t now)noexcept{for(size_t i=0;i<count_;++i)if((results_[i].state==AsyncState::Pending||results_[i].state==AsyncState::Running)&&now>=requests_[i].deadline_ns){results_[i].state=AsyncState::TimedOut;results_[i].status=PLF_TIMEOUT;}}
const ActionResult* ActionRegistry::result(uint64_t h)const noexcept{for(size_t i=0;i<count_;++i)if(results_[i].handle==h)return &results_[i];return nullptr;}
}
