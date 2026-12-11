#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class ExtensionCardinality:uint8_t{Single=1,Multiple=2};
struct ExtensionPoint{std::string owner,id,contract;uint32_t abi_major=1,abi_minor=0;ExtensionCardinality cardinality=ExtensionCardinality::Multiple;};
struct ExtensionMount{std::string module,point,component;uint32_t abi_major=1,abi_minor=0;int32_t priority=0;};
struct ServiceExport{std::string module,id;uint32_t abi_major=1,abi_minor=0;void* instance=nullptr;};
struct ServiceLoan{uint64_t handle=0;void* instance=nullptr;std::string provider;};
class ModuleComposition final{
 static constexpr size_t kMaxPoints=256,kMaxMounts=512,kMaxServices=256,kMaxLoans=512;
 struct LoanRecord{uint64_t handle;std::string consumer,service,provider;};
 std::vector<ExtensionPoint> points_;std::vector<ExtensionMount> mounts_;std::vector<ServiceExport> services_;std::vector<LoanRecord> loans_;uint64_t next_loan_=1;
public:
 [[nodiscard]] plf_status expose(ExtensionPoint);
 [[nodiscard]] plf_status retract(std::string_view owner,std::string_view point)noexcept;
 [[nodiscard]] plf_status mount(ExtensionMount);
 [[nodiscard]] plf_status unmount(std::string_view module,std::string_view point)noexcept;
 [[nodiscard]] std::vector<ExtensionMount> mounted(std::string_view point)const;
 [[nodiscard]] plf_status publish(ServiceExport);
 [[nodiscard]] plf_status unpublish(std::string_view module,std::string_view service)noexcept;
 [[nodiscard]] plf_status acquire(std::string_view consumer,std::string_view service,uint32_t major,uint32_t min_minor,ServiceLoan&);
 [[nodiscard]] plf_status release(uint64_t loan)noexcept;
 [[nodiscard]] bool can_unload(std::string_view module)const noexcept;
 [[nodiscard]] size_t point_count()const noexcept{return points_.size();}
 [[nodiscard]] size_t mount_count()const noexcept{return mounts_.size();}
 [[nodiscard]] size_t service_count()const noexcept{return services_.size();}
};
}
