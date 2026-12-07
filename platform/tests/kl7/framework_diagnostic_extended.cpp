// KL7 on-device Framework ABI inventory and bounded native behavior probes.
// A passed ABI probe is NOT completion of a Framework domain or checklist item.
#include "framework_coverage.hpp"
#include <android/api-level.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <ctime>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>
#include <sys/resource.h>
#include "framework/application/abi/postlain_application.h"
#include "framework/information/abi/postlain_information.h"
#include "framework/resource/abi/postlain_resource.h"
#include "framework/settings/abi/postlain_settings.h"
#include "framework/navigation/abi/postlain_navigation.h"
#include "framework/ui/abi/postlain_ui.h"
#include "framework/reliability/abi/postlain_reliability.h"
#include "framework/activity/abi/postlain_activity.h"
#include "framework/module/abi/postlain_module_framework.h"
#include "framework/data/abi/postlain_data.h"
#include "framework/localization/abi/postlain_localization.h"
#include "framework/interaction/abi/postlain_interaction.h"
#include "framework/sensory/abi/postlain_sensory.h"
#include "framework/design/abi/postlain_design.h"
#include "framework/adaptive/abi/postlain_adaptive.h"
#include "framework/accessibility/abi/postlain_accessibility.h"
#include "framework/integration/abi/postlain_integration.h"
#include "framework/developer/abi/postlain_developer.h"
#include "framework/ecosystem/abi/postlain_ecosystem.h"
#include "framework/ecosystem/abi/postlain_ecosystem_local.h"
#include "framework/ecosystem/abi/postlain_ecosystem_trust.h"
#include "framework/ecosystem/abi/postlain_ecosystem_distribution.h"
#include "framework/ecosystem/abi/postlain_ecosystem_social.h"
#include "framework/ecosystem/abi/postlain_ecosystem_governance.h"
#include "framework/ecosystem/abi/postlain_ecosystem_orchestration.h"
#include "framework/ecosystem/abi/postlain_ecosystem_identity.h"

std::string postlain_framework_policy_json();
namespace {
struct ApiProbe { bool available=false; uint32_t minor=0; };
std::string esc(const char* text) {
 std::string out="\"";
 constexpr char hex[]="0123456789abcdef";
 for(const unsigned char* p=reinterpret_cast<const unsigned char*>(text);*p;++p) {
  const auto c=*p;
  if(c=='\"')out+="\\\"";
  else if(c=='\\')out+="\\\\";
  else if(c=='\n')out+="\\n";
  else if(c<32){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}
  else out+=static_cast<char>(c);
 }
 return out+"\"";
}
uint64_t clock_ns(clockid_t id) {
 timespec t{};
 if(clock_gettime(id,&t)!=0)return 0;
 return static_cast<uint64_t>(t.tv_sec)*1000000000ull+static_cast<uint64_t>(t.tv_nsec);
}
uint64_t percentile(std::vector<uint64_t> samples,uint32_t pct) {
 if(samples.empty())return 0;
 std::sort(samples.begin(),samples.end());
 return samples[(static_cast<size_t>(pct)*(samples.size()-1))/100];
}
struct Behaviour {
 const char* title; bool passed; const char* reason; uint64_t wall_ns;
};
Behaviour local_search() {
 const auto start=clock_ns(CLOCK_MONOTONIC);
 auto* api=pflx_get_api(1u,0u);
 if(!api)return {"Local content/search: create, index, search, remove",false,"Missing ABI",0};
 pflx_local* local=nullptr;
 if(api->create(&local)!=PLF_OK||!local)
  return {"Local content/search: create, index, search, remove",false,"Create failure",clock_ns(CLOCK_MONOTONIC)-start};
 pflx_content item{};item.struct_size=sizeof(item);item.kind=PFLX_KIND_GAME;
 item.available=1;item.id=42;item.title={"KL7 offline",11};
 item.normalized_tags={"test",4};
 const auto put=api->upsert(local,&item);
 pflx_search_query q{};q.struct_size=sizeof(q);q.term={"kl7",3};q.limit=4;
 std::array<pflx_search_result,4> results{};
 size_t needed=0;
 const auto found=api->search(local,&q,results.data(),results.size(),&needed);
 const auto removed=api->remove(local,42);
 const auto released=api->destroy_checked(&local);
 const bool pass=put==PLF_OK&&found==PLF_OK&&needed==1&&results[0].id==42 &&
  removed==PLF_OK&&released==PLF_OK&&!local;
 return {"Local content/search: create, index, search, remove",pass,
  pass?"":"Index/search/ownership mismatch",clock_ns(CLOCK_MONOTONIC)-start};
}
struct Stress {
 bool pass=false;size_t completed=0;
 uint64_t wall=0,thread_cpu=0,p50=0,p95=0,p99=0;
 uint64_t process_peak_rss_kib=0;
};
Stress resource_soak() {
 Stress r{};
 auto* api=pfr_get_api(1u,0u);
 if(!api)return r;
 pfr_cache* cache=nullptr;
 if(api->create(8,4096,&cache)!=PLF_OK||!cache)return r;
 std::vector<uint64_t> samples;
 samples.reserve(256);
 const auto before=clock_ns(CLOCK_MONOTONIC);
 const auto cpu_before=clock_ns(CLOCK_THREAD_CPUTIME_ID);
 const uint8_t bytes[]={4,3,2,1};
 for(uint32_t i=0;i<256;++i) {
  const uint64_t key=static_cast<uint64_t>(i)+1;
  const auto started=clock_ns(CLOCK_MONOTONIC);
  if(api->put(cache,key,bytes,sizeof(bytes),1)!=PLF_OK)break;
  pfr_resource_view view{};view.struct_size=sizeof(view);
  if(api->acquire(cache,key,&view)!=PLF_OK)break;
  const bool verified=view.data&&view.size_bytes==sizeof(bytes)&&view.data[0]==4;
  const auto release=api->release(cache,view.lease);
  const auto remove=api->remove(cache,key);
  if(!verified||release!=PLF_OK||remove!=PLF_OK)break;
  samples.push_back(clock_ns(CLOCK_MONOTONIC)-started);
  ++r.completed;
 }
 const auto cpu_after=clock_ns(CLOCK_THREAD_CPUTIME_ID);
 r.wall=clock_ns(CLOCK_MONOTONIC)-before;
 r.thread_cpu=(cpu_after>=cpu_before)?cpu_after-cpu_before:0;
 r.p50=percentile(samples,50);
 r.p95=percentile(samples,95);
 r.p99=percentile(samples,99);
 struct rusage usage{};
 if(getrusage(RUSAGE_SELF,&usage)==0&&usage.ru_maxrss>0)
  r.process_peak_rss_kib=static_cast<uint64_t>(usage.ru_maxrss);
 const auto released=api->destroy_checked(&cache);
 r.pass=r.completed==256&&released==PLF_OK&&!cache;
 return r;
}
} // namespace

// Returned as a JSON value, embedded in the original Framework v13 report.
// None of these checks increases the number of individually ACCEPTED criteria.
std::string postlain_framework_extended_json(){
 std::array<ApiProbe,26> probes{};
 {const auto* api=pfa_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfa_get_api(0u,0u)==nullptr&&pfa_get_api(1u,api->minor+1u)==nullptr;
  probes[0]={valid,api?api->minor:0u};}
 {const auto* api=pfi_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfi_get_api(0u,0u)==nullptr&&pfi_get_api(1u,api->minor+1u)==nullptr;
  probes[1]={valid,api?api->minor:0u};}
 {const auto* api=pfr_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfr_get_api(0u,0u)==nullptr&&pfr_get_api(1u,api->minor+1u)==nullptr;
  probes[2]={valid,api?api->minor:0u};}
 {const auto* api=pfs_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfs_get_api(0u,0u)==nullptr&&pfs_get_api(1u,api->minor+1u)==nullptr;
  probes[3]={valid,api?api->minor:0u};}
 {const auto* api=pfn_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfn_get_api(0u,0u)==nullptr&&pfn_get_api(1u,api->minor+1u)==nullptr;
  probes[4]={valid,api?api->minor:0u};}
 {const auto* api=pfu_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfu_get_api(0u,0u)==nullptr&&pfu_get_api(1u,api->minor+1u)==nullptr;
  probes[5]={valid,api?api->minor:0u};}
 {const auto* api=pfx_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfx_get_api(0u,0u)==nullptr&&pfx_get_api(1u,api->minor+1u)==nullptr;
  probes[6]={valid,api?api->minor:0u};}
 {const auto* api=pft_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pft_get_api(0u,0u)==nullptr&&pft_get_api(1u,api->minor+1u)==nullptr;
  probes[7]={valid,api?api->minor:0u};}
 {const auto* api=pfm_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfm_get_api(0u,0u)==nullptr&&pfm_get_api(1u,api->minor+1u)==nullptr;
  probes[8]={valid,api?api->minor:0u};}
 {const auto* api=pfd_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfd_get_api(0u,0u)==nullptr&&pfd_get_api(1u,api->minor+1u)==nullptr;
  probes[9]={valid,api?api->minor:0u};}
 {const auto* api=pfl_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfl_get_api(0u,0u)==nullptr&&pfl_get_api(1u,api->minor+1u)==nullptr;
  probes[10]={valid,api?api->minor:0u};}
 {const auto* api=pfi_input_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfi_input_get_api(0u,0u)==nullptr&&pfi_input_get_api(1u,api->minor+1u)==nullptr;
  probes[11]={valid,api?api->minor:0u};}
 {const auto* api=pfsn_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfsn_get_api(0u,0u)==nullptr&&pfsn_get_api(1u,api->minor+1u)==nullptr;
  probes[12]={valid,api?api->minor:0u};}
 {const auto* api=pfdg_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfdg_get_api(0u,0u)==nullptr&&pfdg_get_api(1u,api->minor+1u)==nullptr;
  probes[13]={valid,api?api->minor:0u};}
 {const auto* api=pfaw_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfaw_get_api(0u,0u)==nullptr&&pfaw_get_api(1u,api->minor+1u)==nullptr;
  probes[14]={valid,api?api->minor:0u};}
 {const auto* api=pfa11y_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfa11y_get_api(0u,0u)==nullptr&&pfa11y_get_api(1u,api->minor+1u)==nullptr;
  probes[15]={valid,api?api->minor:0u};}
 {const auto* api=pfix_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfix_get_api(0u,0u)==nullptr&&pfix_get_api(1u,api->minor+1u)==nullptr;
  probes[16]={valid,api?api->minor:0u};}
 {const auto* api=pfdv_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfdv_get_api(0u,0u)==nullptr&&pfdv_get_api(1u,api->minor+1u)==nullptr;
  probes[17]={valid,api?api->minor:0u};}
 {const auto* api=pfe_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfe_get_api(0u,0u)==nullptr&&pfe_get_api(1u,api->minor+1u)==nullptr;
  probes[18]={valid,api?api->minor:0u};}
 {const auto* api=pflx_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pflx_get_api(0u,0u)==nullptr&&pflx_get_api(1u,api->minor+1u)==nullptr;
  probes[19]={valid,api?api->minor:0u};}
 {const auto* api=pfet_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfet_get_api(0u,0u)==nullptr&&pfet_get_api(1u,api->minor+1u)==nullptr;
  probes[20]={valid,api?api->minor:0u};}
 {const auto* api=pfed_get_api(PFED_ABI_MAJOR,PFED_ABI_MINOR);
  const bool valid=api&&api->major==PFED_ABI_MAJOR&&api->struct_size==sizeof(*api)&&
   pfed_get_api(0u,0u)==nullptr&&pfed_get_api(PFED_ABI_MAJOR,api->minor+1u)==nullptr;
  probes[21]={valid,api?api->minor:0u};}
 {const auto* api=pfes_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfes_get_api(0u,0u)==nullptr&&pfes_get_api(1u,api->minor+1u)==nullptr;
  probes[22]={valid,api?api->minor:0u};}
 {const auto* api=pfeg_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfeg_get_api(0u,0u)==nullptr&&pfeg_get_api(1u,api->minor+1u)==nullptr;
  probes[23]={valid,api?api->minor:0u};}
 {const auto* api=pfeo_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfeo_get_api(0u,0u)==nullptr&&pfeo_get_api(1u,api->minor+1u)==nullptr;
  probes[24]={valid,api?api->minor:0u};}
 {const auto* api=pfei_get_api(1u,0u);
  const bool valid=api&&api->major==1u&&api->struct_size==sizeof(*api)&&
   pfei_get_api(0u,0u)==nullptr&&pfei_get_api(1u,api->minor+1u)==nullptr;
  probes[25]={valid,api?api->minor:0u};}

 const auto local=local_search();
 const auto soak=resource_soak();
 uint32_t api_pass=0,domain_abi_pass=0;
 std::ostringstream out;
 out<<"{\"provenance\":\"actual Android ARM64 C ABI calls, not domain feature acceptance\","
    <<"\"api_probes\":[";
 for(size_t i=0;i<probes.size();++i){
  if(i)out<<",";
  const auto& api=probes[i];
  if(api.available)++api_pass;
  out<<"{\"api\":"<<esc(postlain_diag::api_names[i])
    <<",\"status\":"<<(api.available?"\"ABI_PASS\"":"\"ABI_FAIL\"")
    <<",\"minor\":"<<api.minor<<"}";
 }
 out<<"],\"domains\":[";
 for(size_t i=0;i<33;++i){
  const auto& d=postlain_diag::domains[i];
  const auto& p=probes[d.api_index];
  if(i)out<<",";
  if(p.available)++domain_abi_pass;
  out<<"{\"id\":"<<d.id<<",\"name\":"<<esc(d.title)
    <<",\"api\":"<<esc(postlain_diag::api_names[d.api_index])
    <<",\"abi_status\":"<<(p.available?"\"PASS\"":"\"FAIL\"")
    <<",\"functional_acceptance\":\"NOT_MEASURED\"}";
 }
 out<<"],\"behaviour\":[{\"name\":"<<esc(local.title)
    <<",\"status\":"<<(local.passed?"\"PASS\"":"\"FAIL\"")
    <<",\"reason\":"<<esc(local.reason)<<",\"wall_ns\":"<<local.wall_ns<<"}],"
    <<"\"bounded_lifecycle_soak\":{\"name\":\"Resource put/acquire/release/remove\","
    <<"\"status\":"<<(soak.pass?"\"PASS\"":"\"FAIL\"")
    <<",\"completed\":"<<soak.completed<<",\"target\":256,"
    <<"\"wall_ns\":"<<soak.wall<<",\"thread_cpu_ns\":"<<soak.thread_cpu
    <<",\"operation_p50_ns\":"<<soak.p50<<",\"operation_p95_ns\":"<<soak.p95
    <<",\"operation_p99_ns\":"<<soak.p99
    <<",\"process_peak_rss_kib\":"<<soak.process_peak_rss_kib
    <<",\"rss_provenance\":\"getrusage RUSAGE_SELF process peak, NOT Framework-only or delta\"},"
    <<"\"requirements\":[";
 for(size_t i=0;i<186;++i){
  const auto& item=postlain_diag::criteria[i];
  if(i)out<<",";
  out<<"{\"id\":"<<esc(item.id)<<",\"name\":"<<esc(item.title)
    <<",\"source_status\":"<<esc(item.source_status)
    <<",\"abi\":"<<esc(postlain_diag::api_names[postlain_diag::domains[item.domain-1].api_index])
    <<",\"acceptance\":\"NOT_MEASURED\"}";
 }
 out<<"],\"policy_tests\":"<<postlain_framework_policy_json()<<",\"summary\":{\"abi_probes_pass\":"<<api_pass<<",\"abi_probes_total\":26,"
    <<"\"domains_with_abi_pass\":"<<domain_abi_pass<<",\"domains_total\":33,"
    <<"\"source_criteria_mapped\":186,\"criteria_accepted\":0,"
    <<"\"behaviour_pass\":"<<(local.passed?1:0)
    <<",\"soak_pass\":"<<(soak.pass?1:0)
    <<",\"overall_status\":\"NOT_MEASURED\","
    <<"\"caveat\":\"ABI coverage + limited real behavior does NOT qualify 186 requirements. Real OAuth, device integrations, app power and provider gates remain untested.\"}}";
 return out.str();
}
