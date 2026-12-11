#include "product/application/localization_runtime.hpp"
namespace postlain::product {
static bool utf8(std::string_view s){for(size_t i=0;i<s.size();){unsigned char c=s[i];size_t n=c<0x80?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:0;if(!n||i+n>s.size())return false;for(size_t j=1;j<n;++j)if((static_cast<unsigned char>(s[i+j])&0xc0)!=0x80)return false;i+=n;}return true;}
plf_status LocalizationRuntime::add(LocalizedMessage m){if(m.locale.empty()||m.key.empty()||!utf8(m.value))return PLF_INVALID_ARGUMENT;for(auto&x:messages_)if(x.locale==m.locale&&x.key==m.key){x.value=std::move(m.value);return PLF_OK;}messages_.push_back(std::move(m));return PLF_OK;}
plf_status LocalizationRuntime::set_locale(std::string l){if(l.empty())return PLF_INVALID_ARGUMENT;locale_=std::move(l);return PLF_OK;}
std::string_view LocalizationRuntime::lookup(std::string_view k,std::string_view f)const noexcept{for(const auto&m:messages_)if(m.locale==locale_&&m.key==k)return m.value;for(const auto&m:messages_)if(m.locale=="en"&&m.key==k)return m.value;return f;}
}
