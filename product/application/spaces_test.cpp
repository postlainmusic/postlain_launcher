#include "product/application/spaces.hpp"
int main(){
 using namespace postlain::product;
 ContentLibrary l;
 if(l.add("content://d","d","application/pdf")!=PLF_OK)return 1;
 SessionResume r;
 ProductivityWorkspace w;
 if(w.record_open(l,r,"content://d",2)!=PLF_OK||!r.valid()||r.state().kind!=SessionKind::Workspace)return 2;
 return 0;
}
