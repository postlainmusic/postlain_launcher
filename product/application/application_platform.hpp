#pragma once
#include "product/application/module_composition.hpp"
#include "product/application/platform_services.hpp"
#include "product/application/theme_runtime.hpp"
#include "product/application/motion_runtime.hpp"
#include "product/application/media_runtime.hpp"
#include "product/application/module_bus.hpp"
#include "product/application/hot_composition.hpp"
#include "product/application/localization_runtime.hpp"
#include "product/application/action_registry.hpp"
#include "product/application/host_capabilities.hpp"
namespace postlain::product {
// Stable Product-layer facade. It composes existing Controller/Foundation authority
// with module-facing services; it is not a second scheduler or dependency planner.
class ApplicationPlatform final{
 ModuleComposition composition_{};PlatformEventBus events_{};BudgetTree budgets_{};ThemeRuntime theme_{};MotionRuntime motion_{};MediaRuntime media_{};ModuleBus messages_{};RouteRegistry routes_{};HotComposition hot_{};LocalizationRuntime localization_{};ActionRegistry actions_{HostCapabilityManifest::kCapabilities};
public:
 [[nodiscard]] ModuleComposition& composition()noexcept{return composition_;}
 [[nodiscard]] PlatformEventBus& events()noexcept{return events_;}
 [[nodiscard]] BudgetTree& budgets()noexcept{return budgets_;}
 [[nodiscard]] ThemeRuntime& theme()noexcept{return theme_;}
 [[nodiscard]] MotionRuntime& motion()noexcept{return motion_;}
 [[nodiscard]] MediaRuntime& media()noexcept{return media_;}
 [[nodiscard]] ModuleBus& messages()noexcept{return messages_;}
 [[nodiscard]] RouteRegistry& routes()noexcept{return routes_;}
 [[nodiscard]] HotComposition& hot_swap()noexcept{return hot_;}
 [[nodiscard]] LocalizationRuntime& localization()noexcept{return localization_;}
 [[nodiscard]] ActionRegistry& actions()noexcept{return actions_;}
 [[nodiscard]] static constexpr uint64_t capabilities()noexcept{return HostCapabilityManifest::kCapabilities;}
};
}