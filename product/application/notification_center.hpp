#pragma once
#include <cstdint>
#include <deque>
#include <string>
namespace postlain::product {
enum class NoticePriority:uint8_t{Ambient,Normal,Urgent};
struct Notice{uint64_t id=0;std::string title,text;NoticePriority priority=NoticePriority::Normal;bool read=false;};
class NotificationCenter final{static constexpr size_t kMax=64;std::deque<Notice> q_;bool quiet_=false;public:void set_quiet(bool q)noexcept{quiet_=q;}[[nodiscard]] bool quiet()const noexcept{return quiet_;}void push(Notice);[[nodiscard]] const std::deque<Notice>& items()const noexcept{return q_;}[[nodiscard]] bool should_interrupt(const Notice&n,bool console_mode)const noexcept{return !quiet_&&n.priority==NoticePriority::Urgent&&!console_mode;}bool mark_read(uint64_t)noexcept;};
}
