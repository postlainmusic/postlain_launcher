// Focused, bounded on-device negative-policy and lifecycle tests.
// No real identity, device integration, network, payment or provider calls.
#include <cstdint>
#include <ctime>
#include <sstream>
#include <string>
#include "framework/reliability/abi/postlain_reliability.h"
#include "framework/ecosystem/abi/postlain_ecosystem_orchestration.h"
#include "framework/ecosystem/abi/postlain_ecosystem_distribution.h"
#include "framework/ecosystem/abi/postlain_ecosystem_social.h"
#include "framework/ecosystem/abi/postlain_ecosystem_governance.h"
#include "framework/integration/abi/postlain_integration.h"

namespace {
using TestFn=bool (*)();
struct TestCase {const char* name;TestFn execute;};
uint64_t elapsed_ns(){
 timespec ts{};clock_gettime(CLOCK_MONOTONIC,&ts);
 return uint64_t(ts.tv_sec)*1000000000u+uint64_t(ts.tv_nsec);
}
bool fault_registry(){
 const auto* api=pfx_get_api(1,1);
 if(!api)return false;
 pfx_reliability* ctx=nullptr;
 if(api->create(&ctx)!=PLF_OK||!ctx)return false;
 pfx_service_policy pol{};
 pol.struct_size=sizeof(pol);pol.max_attempts=3;pol.service={"kl7-test",8};
 pol.base_backoff_ticks=10;pol.max_backoff_ticks=80;
 bool pass=api->register_service(ctx,&pol)==PLF_OK;
 uint32_t mode=11;
 pass=pass&&api->safe_mode_get(ctx,&mode)==PLF_OK&&mode==0;
 pass=pass&&api->safe_mode(ctx,1,nullptr,nullptr)!=PLF_OK;
 pass=pass&&api->inject_failure(ctx,pol.service,PLF_INTERNAL_ERROR,100,0)!=PLF_OK;
 pfx_service_snapshot snap{};snap.struct_size=sizeof(snap);
 pass=pass&&api->snapshot(ctx,pol.service,&snap)==PLF_OK&&snap.total_failures==0;
 pass=pass&&api->record_failure(ctx,pol.service,PLF_INTERNAL_ERROR,100)==PLF_OK;
 pass=pass&&api->snapshot(ctx,pol.service,&snap)==PLF_OK&&snap.total_failures==1;
 pass=pass&&api->record_success(ctx,pol.service)==PLF_OK;
 pass=pass&&api->snapshot(ctx,pol.service,&snap)==PLF_OK&&snap.total_recoveries==1;
 return (api->destroy_checked(&ctx)==PLF_OK&&!ctx)&&pass;
}
bool orchestration_consent_and_budget(){
 const auto* api=pfeo_get_api(1,0);if(!api)return false;
 pfeo_orchestrator* obj=nullptr;
 if(api->create(&obj)!=PLF_OK||!obj)return false;
 pfeo_delta delta{};delta.struct_size=sizeof(delta);delta.category=1;
 delta.operation=1;delta.id=77;delta.created_ns=100;delta.encrypted=1;delta.authorized=1;
 delta.updated_revision=2;delta.base_revision=1;
 bool pass=api->delta_add(obj,&delta)==PLF_OK;
 pfeo_delta out{};out.struct_size=sizeof(out);
 pass=pass&&api->delta_next(obj,0,1,&out)!=PLF_OK;
 pass=pass&&api->delta_next(obj,1,0,&out)!=PLF_OK;
 pass=pass&&api->delta_next(obj,1,1,&out)==PLF_OK&&out.id==77;
 pass=pass&&api->delta_ack(obj,77,1)!=PLF_OK;
 pass=pass&&api->delta_ack(obj,77,2)==PLF_OK;
 pfeo_policy pol{};pol.struct_size=sizeof(pol);pol.rule_id=5;pol.event_id=90;
 pol.action_code=1;pol.required_capabilities=4;pol.max_cost_minor_units=20;
 pass=pass&&api->policy_register(obj,&pol)==PLF_OK;
 pfeo_decision decision{};decision.struct_size=sizeof(decision);
 pass=pass&&api->decide(obj,90,0,20,&decision)==PLF_OK&&decision.status==PFEO_DECISION_DENY;
 decision={};decision.struct_size=sizeof(decision);
 pass=pass&&api->decide(obj,90,4,10,&decision)==PLF_OK&&decision.status==PFEO_DECISION_REQUIRE_APPROVAL;
 decision={};decision.struct_size=sizeof(decision);
 pass=pass&&api->decide(obj,90,4,30,&decision)==PLF_OK&&decision.status==PFEO_DECISION_ALLOW;
 return (api->destroy_checked(&obj)==PLF_OK&&!obj)&&pass;
}
bool install_requires_crypto_verifier(){
 const auto* api=pfed_get_api(PFED_ABI_MAJOR,PFED_ABI_MINOR);if(!api)return false;
 pfed_catalog* catalog=nullptr;
 if(api->create(42,&catalog)!=PLF_OK||!catalog)return false;
 pfed_package pkg{};pkg.struct_size=sizeof(pkg);pkg.kind=PFED_TYPE_THEME;
 pkg.channel=PFED_CHANNEL_STABLE;pkg.id={"postlain.theme",14};
 pkg.issuer={"postlain",8};pkg.version=1;pkg.byte_size=512;pkg.hash=42;
 pkg.minimum_abi=1;pkg.protected_brand_id=42;
 uint8_t fake_manifest[64]={};
 pfed_trust trust{};trust.struct_size=sizeof(trust);
 trust.strict_signature=1;trust.owner_approval=1;trust.host_permission=1;
 bool pass=api->register_signed(catalog,&pkg,fake_manifest,sizeof(fake_manifest),&trust)!=PLF_OK;
 pfed_package found{};found.struct_size=sizeof(found);
 pass=pass&&api->inspect(catalog,pkg.id,&found)==PLF_NOT_FOUND;
 return (api->destroy_checked(&catalog)==PLF_OK&&!catalog)&&pass;
}
bool social_requires_consent_and_expiry(){
 const auto* api=pfes_get_api(1,0);if(!api)return false;
 pfes_social* social=nullptr;
 if(api->create(&social)!=PLF_OK||!social)return false;
 pfes_peer peer{};peer.struct_size=sizeof(peer);peer.id=22;
 peer.capabilities=1;peer.presence=PFES_PEER_AVAILABLE;
 peer.expires_ns=500;peer.consent=0;
 bool pass=api->peer_update(social,&peer)==PLF_OK;
 pfes_handoff handoff{};handoff.struct_size=sizeof(handoff);
 handoff.permission=PFES_PERMISSION_VIEW;handoff.source_platform=1;handoff.target_platform=2;
 handoff.peer_id=22;handoff.session_id=99;handoff.capabilities=1;
 handoff.expiry_ns=400;handoff.requires_confirmation=1;
 pass=pass&&api->handoff_offer(social,&handoff)!=PLF_OK;
 peer.consent=1;
 pass=pass&&api->peer_update(social,&peer)==PLF_OK;
 pass=pass&&api->handoff_offer(social,&handoff)==PLF_OK;
 pass=pass&&api->handoff_accept(social,99,22,400)!=PLF_OK;
 pass=pass&&api->handoff_accept(social,99,22,300)==PLF_OK;
 pfes_handoff result{};result.struct_size=sizeof(result);
 pass=pass&&api->handoff_get(social,99,&result)==PLF_OK&&result.accepted==1;
 pass=pass&&api->handoff_revoke(social,99)==PLF_OK;
 return (api->destroy_checked(&social)==PLF_OK&&!social)&&pass;
}
bool finance_production_denied(){
 const auto* api=pfeg_get_api(1,0);if(!api)return false;
 pfeg_governance* gov=nullptr;
 if(api->create(&gov)!=PLF_OK||!gov)return false;
 pfeg_payment payment{};payment.struct_size=sizeof(payment);
 payment.environment=PFEG_PRODUCTION;payment.kind=PFEG_CHARGE;
 payment.id=1;payment.subject_id=2;payment.product_id=3;
 payment.currency_code=840;payment.minor_units=500;payment.provider_approved=1;
 bool pass=api->ledger_apply(gov,&payment)!=PLF_OK;
 pfeg_ledger_result ledger{};ledger.struct_size=sizeof(ledger);
 pass=pass&&api->ledger_snapshot(gov,&ledger)==PLF_OK&&ledger.entries==0;
 return (api->destroy_checked(&gov)==PLF_OK&&!gov)&&pass;
}
bool native_identity_provider_missing(){
 const auto* api=pfix_get_api(1,1);if(!api)return false;
 pfix_gateway* gateway=nullptr;
 // NULL host app intentionally tests explicit caller-owned integration contract.
 bool pass=api->create(nullptr,&gateway)!=PLF_OK&&!gateway;
 return pass;
}
}
std::string postlain_framework_policy_json(){
 constexpr TestCase tests[]={
  {"Reliability: fault, recovery, unauthorized injection",fault_registry},
  {"Orchestration: consent, offline, revision, cost",orchestration_consent_and_budget},
  {"Distribution: reject unverified manifest",install_requires_crypto_verifier},
  {"Social: consent and expiry",social_requires_consent_and_expiry},
  {"Governance: reject production payment",finance_production_denied},
  {"Integration: reject missing application host",native_identity_provider_missing}
 };
 std::ostringstream out;out<<"{\"scope\":\"local in-memory negative-policy probes only\",\"cases\":[";
 unsigned passes=0;size_t i=0;
 for(const auto& test:tests){
  if(i++)out<<",";
  const uint64_t started=elapsed_ns();
  bool result=false;
  try{result=test.execute();}catch(...){result=false;}
  const uint64_t duration=elapsed_ns()-started;
  passes+=result?1u:0u;
  out<<"{\"name\":\""<<test.name<<"\",\"status\":\""
     <<(result?"PASS":"FAIL")<<"\",\"wall_ns\":"<<duration<<"}";
 }
 out<<"],\"passed\":"<<passes<<",\"total\":"<<std::size(tests)
   <<",\"provider_e2e\":\"NOT_MEASURED\"}";
 return out.str();
}
