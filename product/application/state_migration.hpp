#pragma once
#include <cstdint>
#include <string>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
struct MigrationPlan{uint32_t from_schema=0,to_schema=0;uint64_t generation=0;};
class StateMigration final{
 MigrationPlan plan_{};std::string staged_{};bool begun_=false,validated_=false;
public:
 [[nodiscard]] plf_status begin(MigrationPlan)noexcept;
 [[nodiscard]] plf_status stage(std::string)noexcept;
 [[nodiscard]] plf_status validate(bool)noexcept;
 [[nodiscard]] plf_status commit(std::string& durable_state,uint32_t& durable_schema)noexcept;
 void rollback()noexcept;
 [[nodiscard]] bool pending()const noexcept{return begun_;}
};
}
