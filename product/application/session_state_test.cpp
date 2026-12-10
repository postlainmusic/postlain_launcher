#include "product/application/session_state.hpp"
#define C(x) do{if(!(x))return __LINE__;}while(0)
int main(){
 using namespace postlain::product;
 SessionResume r;
 r.record(SessionKind::Workspace,"content://document",0,7);
 C(r.valid());
 auto s=serialize_resume(r.state());
 ResumeState o{};
 C(deserialize_resume(s,o)==PLF_OK);
 C(o.kind==SessionKind::Workspace&&o.position_ms==0&&o.updated_seq==7&&o.target=="content://document");
 ResumeState keep=o;
 C(deserialize_resume("bad",o)!=PLF_OK&&o.target==keep.target);
 return 0;
}
