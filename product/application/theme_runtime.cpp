#include "product/application/theme_runtime.hpp"
namespace postlain::product {
plf_status ThemeRuntime::activate(std::string p,uint64_t g,std::vector<ThemeToken> t){if(p.empty()||!g)return PLF_INVALID_ARGUMENT;for(size_t i=0;i<t.size();++i){if(t[i].id.empty())return PLF_INVALID_ARGUMENT;for(size_t j=i+1;j<t.size();++j)if(t[i].id==t[j].id)return PLF_ALREADY_EXISTS;}provider_=std::move(p);generation_=g;tokens_=std::move(t);return PLF_OK;}
const ThemeToken* ThemeRuntime::token(std::string_view id)const noexcept{for(const auto&t:tokens_)if(t.id==id)return &t;return nullptr;}
}
