#include "product/application/notification_center.hpp"
namespace postlain::product {void NotificationCenter::push(Notice n){for(auto&i:q_)if(i.id==n.id){i=std::move(n);return;}if(q_.size()==kMax)q_.pop_front();q_.push_back(std::move(n));}bool NotificationCenter::mark_read(uint64_t id)noexcept{for(auto&i:q_)if(i.id==id){i.read=true;return true;}return false;}}
