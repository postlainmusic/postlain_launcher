#pragma once
#include <array>
#include <cstdint>
namespace postlain::product {
enum class HostEvent:uint16_t{AccountChanged=1,NetworkChanged=2,ControllerChanged=3,ThemeChanged=4,ModuleChanged=5,MemoryPressure=6,ThermalChanged=7,Foreground=8,Background=9,DisplayChanged=10};
struct EventRecord{uint64_t sequence=0;HostEvent event=HostEvent::Foreground;uint64_t value=0;};
class EventBus final{static constexpr size_t kCapacity=64;std::array<EventRecord,kCapacity> q_{};uint64_t write_=0,read_=0;public:void publish(HostEvent e,uint64_t value=0)noexcept{q_[write_%kCapacity]={write_+1,e,value};++write_;if(write_-read_>kCapacity)read_=write_-kCapacity;}[[nodiscard]] bool poll(EventRecord&out)noexcept{if(read_==write_)return false;out=q_[read_%kCapacity];++read_;return true;}[[nodiscard]] uint64_t dropped()const noexcept{return write_>kCapacity&&read_==write_-kCapacity?write_-kCapacity:0;}};
}
