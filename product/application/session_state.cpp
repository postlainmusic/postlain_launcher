#include "product/application/session_state.hpp"
#include <charconv>
namespace postlain::product {
std::string serialize_resume(const ResumeState&s){return "PRES1\n"+std::to_string((unsigned)s.kind)+"\t"+std::to_string(s.position_ms)+"\t"+std::to_string(s.updated_seq)+"\t"+s.target+"\n";}
plf_status deserialize_resume(const std::string&t,ResumeState&out) noexcept{try{if(t.rfind("PRES1\n",0)!=0)return PLF_INVALID_ARGUMENT;auto p=t.find('\n')+1,a=t.find('\t',p),b=t.find('\t',a+1),c=t.find('\t',b+1),e=t.find('\n',c+1);if(a==std::string::npos||b==std::string::npos||c==std::string::npos||e==std::string::npos)return PLF_INVALID_ARGUMENT;unsigned k=0;uint64_t pos=0,seq=0;auto cv=[&](auto&v,size_t x,size_t y){auto r=std::from_chars(t.data()+x,t.data()+y,v);return r.ec==std::errc{}&&r.ptr==t.data()+y;};if(!cv(k,p,a)||(k!=0&&k!=1&&k!=3)||!cv(pos,a+1,b)||!cv(seq,b+1,c)||e==c+1)return PLF_INVALID_ARGUMENT;ResumeState n{static_cast<SessionKind>(k),t.substr(c+1,e-c-1),pos,seq};out=std::move(n);return PLF_OK;}catch(...){return PLF_OUT_OF_MEMORY;}}
void SessionResume::record(SessionKind k,std::string target,uint64_t pos,uint64_t seq){state_={k,std::move(target),pos,seq};valid_=!state_.target.empty();}
}
