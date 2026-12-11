#include "product/application/security_policy.hpp"
#include <cctype>
namespace postlain::product {
plf_status ModuleSecurityPolicy::validate_id(std::string_view s)noexcept{if(s.empty()||s.size()>96)return PLF_INVALID_ARGUMENT;for(char c:s)if(!(std::isalnum(static_cast<unsigned char>(c))||c=='.'||c=='_'||c=='-'))return PLF_INVALID_ARGUMENT;return PLF_OK;}
plf_status ModuleSecurityPolicy::validate_uri(std::string_view m,std::string_view u)noexcept{if(validate_id(m)!=PLF_OK||u.find("..")!=std::string_view::npos)return PLF_INVALID_ARGUMENT;const std::string p="module://"+std::string(m)+"/";if(u.rfind(p,0)==0||u.rfind("system://",0)==0||u.rfind("theme://",0)==0||u.rfind("shared://",0)==0)return PLF_OK;return PLF_INCOMPATIBLE_SERVICE;}
plf_status ModuleSecurityPolicy::authorize(uint64_t g,uint64_t r)noexcept{return (r&~g)?PLF_INCOMPATIBLE_SERVICE:PLF_OK;}
}
