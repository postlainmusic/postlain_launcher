#ifndef POSTLAIN_ECOSYSTEM_DISTRIBUTION_H
#define POSTLAIN_ECOSYSTEM_DISTRIBUTION_H
#include "framework/ecosystem/abi/postlain_ecosystem.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { PFED_ABI_MAJOR=1,PFED_ABI_MINOR=1,PFED_MAX_PACKAGES=64,
       PFED_MAX_NAME=96 };
enum { PFED_TYPE_THEME=1,PFED_TYPE_EXTENSION=2,PFED_TYPE_UPDATE=3 };
enum { PFED_CHANNEL_STABLE=1,PFED_CHANNEL_BETA=2,PFED_CHANNEL_EXPERIMENTAL=3 };
typedef struct pfed_catalog pfed_catalog;
typedef struct pfed_package {
 uint32_t struct_size,kind,channel,flags;
 plf_string_view id,issuer;
 uint64_t version,minimum_abi,capabilities,protected_brand_id;
 uint64_t byte_size,hash;
 plf_string_view signature; /* encoded issuer signature, copied by catalog */
} pfed_package;
typedef struct pfed_trust {
 uint32_t struct_size,strict_signature,owner_approval,host_permission;
 uint64_t allowed_capabilities;
 void* user;
 /* Must verify issuer signature against an actual pinned trusted key,
  * with canonical signed payload provided by caller. */
 plf_status (*verify)(void*,const uint8_t*,size_t,const pfed_package*);
} pfed_trust;
typedef struct pfed_install_plan {
 uint32_t struct_size,allowed,requires_os_install,rollback_possible;
 uint64_t version,required_bytes,capabilities;
} pfed_install_plan;
typedef struct pfed_api_v1 {
 uint32_t struct_size,major,minor;
 plf_status (*create)(uint64_t original_protected_brand,pfed_catalog**);
 plf_status (*destroy_checked)(pfed_catalog**);
 plf_status (*register_signed)(pfed_catalog*,const pfed_package*,
    const uint8_t* signed_manifest,size_t,const pfed_trust*);
 plf_status (*inspect)(pfed_catalog*,plf_string_view,pfed_package*);
 plf_status (*plan)(pfed_catalog*,plf_string_view,uint64_t current_version,
     uint64_t platform_abi,const pfed_trust*,pfed_install_plan*);
 plf_status (*unregister_checked)(pfed_catalog*,plf_string_view,uint32_t in_use);
} pfed_api_v1;
const pfed_api_v1* pfed_get_api(uint32_t,uint32_t);
#ifdef __cplusplus
}
#endif
#endif
