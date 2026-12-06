#pragma once
#include <cstdint>
#include <string_view>
namespace postlain::product {
enum class PayloadOwner:uint8_t{Apk,Cloudflare,Local};
struct DistributionPath{std::string_view name;PayloadOwner owner;bool executable_payload;};
inline constexpr DistributionPath kDistributionPaths[]={
 {"Analyzer",PayloadOwner::Cloudflare,false},{"Artwork",PayloadOwner::Cloudflare,false},{"Backups",PayloadOwner::Local,false},
 {"Cache",PayloadOwner::Local,false},{"Cinema",PayloadOwner::Cloudflare,false},{"Config",PayloadOwner::Cloudflare,false},
 {"Drivers",PayloadOwner::Cloudflare,true},{"Languages",PayloadOwner::Cloudflare,false},{"Logs",PayloadOwner::Local,false},
 {"Manifests",PayloadOwner::Cloudflare,false},{"Media",PayloadOwner::Cloudflare,false},{"Mods",PayloadOwner::Cloudflare,true},
 {"Modules",PayloadOwner::Cloudflare,true},{"Music",PayloadOwner::Cloudflare,false},{"Profiles",PayloadOwner::Local,false},
 {"Runtimes",PayloadOwner::Cloudflare,true},{"Saves",PayloadOwner::Local,false},{"Screenshots",PayloadOwner::Local,false},
 {"Themes",PayloadOwner::Cloudflare,false},{"Updates",PayloadOwner::Local,false}
};
[[nodiscard]] const DistributionPath* distribution_path(std::string_view) noexcept;
}
