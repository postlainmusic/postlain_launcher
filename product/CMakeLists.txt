add_library(postlain_product_application STATIC
    application/application_context.cpp
    application/host_services.cpp
    application/action_registry.cpp
    application/native_application_host.cpp
    application/experience_session.cpp
    application/content_library.cpp
    application/layout.cpp
    application/recovery.cpp
    application/readiness.cpp
    application/accessibility.cpp
    application/input_mode.cpp
    application/experience_contract.cpp
    application/design_tokens.cpp
    application/sonic.cpp
    application/experience_flow.cpp
    application/experience_state_machine.cpp
    application/presentation_manifest.cpp
    application/resource_resolver.cpp
    application/module_asset_provider.cpp
    application/texture_cache.cpp
    application/controller_map.cpp
    application/settings_model.cpp
    application/universal_search.cpp
    application/gaming.cpp
    application/spaces.cpp
    application/update_policy.cpp
    application/entitlement.cpp
    application/session_state.cpp
    application/state_migration.cpp
    application/notification_center.cpp
    application/universal_hub.cpp
    application/launch_policy.cpp
    application/module_manager.cpp
    application/module_composition.cpp
    application/platform_services.cpp
    application/theme_runtime.cpp
    application/motion_runtime.cpp
    application/media_runtime.cpp
    application/module_manifest_v2.cpp
    application/module_bus.cpp
    application/hot_composition.cpp
    application/localization_runtime.cpp
    application/security_policy.cpp
    application/discovery.cpp
    application/installed_library.cpp
    application/distribution_layout.cpp
    application/distribution_runtime.cpp
    application/distribution_transaction.cpp
    application/visual_semantics.cpp
    application/catalog_manifest.cpp
    application/catalog_canonical.cpp
    application/module_runtime.cpp
    application/catalog_wire.cpp
    application/catalog_json.cpp
    application/technology_bridge.cpp
)
add_library(postlain::product_application ALIAS postlain_product_application)
target_compile_features(postlain_product_application PUBLIC cxx_std_20)
target_include_directories(postlain_product_application PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(postlain_product_application PUBLIC postlain::application postlain::module postlain::activity postlain::ecosystem_trust postlain::ecosystem_distribution)
if(MSVC)
  target_compile_options(postlain_product_application PRIVATE /W4 /permissive-)
else()
  target_compile_options(postlain_product_application PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(BUILD_TESTING)
  add_executable(postlain_product_scene_test android/product_scene_test.cpp)
  target_link_libraries(postlain_product_scene_test PRIVATE postlain::product_application postlain::platform postlain::ui postlain::navigation postlain::settings)
  add_test(NAME postlain_product_scene COMMAND postlain_product_scene_test)
  set_tests_properties(postlain_product_scene PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
  add_executable(postlain_product_host_capabilities_test application/host_capabilities_test.cpp)
  target_link_libraries(postlain_product_host_capabilities_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_host_capabilities COMMAND postlain_product_host_capabilities_test)
  add_executable(postlain_product_host_contract_test application/host_contract_test.cpp)
  target_link_libraries(postlain_product_host_contract_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_host_contract COMMAND postlain_product_host_contract_test)
  add_executable(postlain_product_bootstrap_test application/bootstrap_test.cpp)
  target_link_libraries(postlain_product_bootstrap_test PRIVATE postlain::product_application postlain::platform postlain::ui)
  add_test(NAME postlain_product_bootstrap COMMAND postlain_product_bootstrap_test)
  add_executable(postlain_product_shell_test application/shell_test.cpp)
  target_link_libraries(postlain_product_shell_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_shell COMMAND postlain_product_shell_test)
  add_executable(postlain_product_recovery_test application/recovery_test.cpp)
  target_link_libraries(postlain_product_recovery_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_recovery COMMAND postlain_product_recovery_test)
  add_executable(postlain_product_lifecycle_stress_test application/lifecycle_stress_test.cpp)
  target_link_libraries(postlain_product_lifecycle_stress_test PRIVATE postlain::product_application postlain::platform)
  add_test(NAME postlain_product_lifecycle_stress COMMAND postlain_product_lifecycle_stress_test)
  add_executable(postlain_product_foundation_qualification_test application/foundation_qualification_test.cpp)
  target_link_libraries(postlain_product_foundation_qualification_test PRIVATE postlain::product_application postlain::platform)
  add_test(NAME postlain_product_foundation_qualification COMMAND postlain_product_foundation_qualification_test)
  add_executable(postlain_product_experience_contract_test application/experience_contract_test.cpp)
  target_link_libraries(postlain_product_experience_contract_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_experience_contract COMMAND postlain_product_experience_contract_test)
  add_executable(postlain_product_texture_cache_test application/texture_cache_test.cpp)
  target_link_libraries(postlain_product_texture_cache_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_texture_cache COMMAND postlain_product_texture_cache_test)
  add_executable(postlain_product_module_asset_provider_test application/module_asset_provider_test.cpp)
  target_link_libraries(postlain_product_module_asset_provider_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_module_asset_provider COMMAND postlain_product_module_asset_provider_test)
  add_executable(postlain_product_resource_resolver_test application/resource_resolver_test.cpp)
  target_link_libraries(postlain_product_resource_resolver_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_resource_resolver COMMAND postlain_product_resource_resolver_test)
  add_executable(postlain_product_presentation_manifest_test application/presentation_manifest_test.cpp)
  target_link_libraries(postlain_product_presentation_manifest_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_presentation_manifest COMMAND postlain_product_presentation_manifest_test)
  add_executable(postlain_product_startup_visual_test application/startup_visual_test.cpp)
  target_link_libraries(postlain_product_startup_visual_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_startup_visual COMMAND postlain_product_startup_visual_test)
  set_tests_properties(postlain_product_startup_visual PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
  add_executable(postlain_product_experience_state_machine_test application/experience_state_machine_test.cpp)
  target_link_libraries(postlain_product_experience_state_machine_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_experience_state_machine COMMAND postlain_product_experience_state_machine_test)
  add_executable(postlain_product_experience_flow_test application/experience_flow_test.cpp)
  target_link_libraries(postlain_product_experience_flow_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_experience_flow COMMAND postlain_product_experience_flow_test)
  add_executable(postlain_product_experience_settings_test application/experience_settings_test.cpp)
  target_link_libraries(postlain_product_experience_settings_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_experience_settings COMMAND postlain_product_experience_settings_test)
  add_executable(postlain_product_universal_search_test application/universal_search_test.cpp)
  target_link_libraries(postlain_product_universal_search_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_universal_search COMMAND postlain_product_universal_search_test)
  add_executable(postlain_product_gaming_test application/gaming_test.cpp)
  target_link_libraries(postlain_product_gaming_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_gaming COMMAND postlain_product_gaming_test)
  add_executable(postlain_product_spaces_test application/spaces_test.cpp)
  target_link_libraries(postlain_product_spaces_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_spaces COMMAND postlain_product_spaces_test)
  add_executable(postlain_product_technology_bridge_test application/technology_bridge_test.cpp)
  target_link_libraries(postlain_product_technology_bridge_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_technology_bridge COMMAND postlain_product_technology_bridge_test)
  add_executable(postlain_product_content_library_v2_test application/content_library_v2_test.cpp)
  target_link_libraries(postlain_product_content_library_v2_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_content_library_v2 COMMAND postlain_product_content_library_v2_test)
  add_executable(postlain_product_update_policy_test application/update_policy_test.cpp)
  target_link_libraries(postlain_product_update_policy_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_update_policy COMMAND postlain_product_update_policy_test)
  add_executable(postlain_product_session_state_test application/session_state_test.cpp)
  target_link_libraries(postlain_product_session_state_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_session_state COMMAND postlain_product_session_state_test)
  add_executable(postlain_product_state_migration_test application/state_migration_test.cpp)
  target_link_libraries(postlain_product_state_migration_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_state_migration COMMAND postlain_product_state_migration_test)
  add_executable(postlain_product_notification_center_test application/notification_center_test.cpp)
  target_link_libraries(postlain_product_notification_center_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_notification_center COMMAND postlain_product_notification_center_test)
  add_executable(postlain_product_technology_center_test application/technology_center_test.cpp)
  target_link_libraries(postlain_product_technology_center_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_technology_center COMMAND postlain_product_technology_center_test)
  add_executable(postlain_product_universal_hub_test application/universal_hub_test.cpp)
  target_link_libraries(postlain_product_universal_hub_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_universal_hub COMMAND postlain_product_universal_hub_test)
  add_executable(postlain_product_launch_policy_test application/launch_policy_test.cpp)
  target_link_libraries(postlain_product_launch_policy_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_launch_policy COMMAND postlain_product_launch_policy_test)
  add_executable(postlain_product_final_hierarchical_platform_test application/final_hierarchical_platform_test.cpp)
  target_link_libraries(postlain_product_final_hierarchical_platform_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_final_hierarchical_platform COMMAND postlain_product_final_hierarchical_platform_test)
  add_executable(postlain_product_platform_capability_matrix_test application/platform_capability_matrix_test.cpp)
  target_link_libraries(postlain_product_platform_capability_matrix_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_platform_capability_matrix COMMAND postlain_product_platform_capability_matrix_test)
  add_executable(postlain_product_final_platform_contract_test application/final_platform_contract_test.cpp)
  target_link_libraries(postlain_product_final_platform_contract_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_final_platform_contract COMMAND postlain_product_final_platform_contract_test)
  add_executable(postlain_product_module_bus_test application/module_bus_test.cpp)
  target_link_libraries(postlain_product_module_bus_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_module_bus COMMAND postlain_product_module_bus_test)
  add_executable(postlain_product_platform_qualification_test application/platform_qualification_test.cpp)
  target_link_libraries(postlain_product_platform_qualification_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_platform_qualification COMMAND postlain_product_platform_qualification_test)
  add_executable(postlain_product_platform_services_test application/platform_services_test.cpp)
  target_link_libraries(postlain_product_platform_services_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_platform_services COMMAND postlain_product_platform_services_test)
  add_executable(postlain_product_module_composition_test application/module_composition_test.cpp)
  target_link_libraries(postlain_product_module_composition_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_module_composition COMMAND postlain_product_module_composition_test)
  add_executable(postlain_product_module_manager_test application/module_manager_test.cpp)
  target_link_libraries(postlain_product_module_manager_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_module_manager COMMAND postlain_product_module_manager_test)
  add_executable(postlain_product_discovery_test application/discovery_test.cpp)
  target_link_libraries(postlain_product_discovery_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_discovery COMMAND postlain_product_discovery_test)
  add_executable(postlain_product_installed_library_test application/installed_library_test.cpp)
  target_link_libraries(postlain_product_installed_library_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_installed_library COMMAND postlain_product_installed_library_test)
  add_executable(postlain_product_distribution_layout_test application/distribution_layout_test.cpp)
  target_link_libraries(postlain_product_distribution_layout_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_distribution_layout COMMAND postlain_product_distribution_layout_test)
  add_executable(postlain_product_distribution_runtime_test application/distribution_runtime_test.cpp)
  target_link_libraries(postlain_product_distribution_runtime_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_distribution_runtime COMMAND postlain_product_distribution_runtime_test)
  add_executable(postlain_product_storage_backend_test application/storage_backend_test.cpp)
  target_link_libraries(postlain_product_storage_backend_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_storage_backend COMMAND postlain_product_storage_backend_test)
  add_executable(postlain_product_catalog_manifest_test application/catalog_manifest_test.cpp)
  target_link_libraries(postlain_product_catalog_manifest_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_catalog_manifest COMMAND postlain_product_catalog_manifest_test)
  add_executable(postlain_product_catalog_canonical_test application/catalog_canonical_test.cpp)
  target_link_libraries(postlain_product_catalog_canonical_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_catalog_canonical COMMAND postlain_product_catalog_canonical_test)
  add_executable(postlain_product_catalog_wire_test application/catalog_wire_test.cpp)
  target_link_libraries(postlain_product_catalog_wire_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_catalog_wire COMMAND postlain_product_catalog_wire_test)
  add_executable(postlain_product_catalog_json_test application/catalog_json_test.cpp)
  target_link_libraries(postlain_product_catalog_json_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_catalog_json COMMAND postlain_product_catalog_json_test)
  add_executable(postlain_product_distribution_transaction_test application/distribution_transaction_test.cpp)
  target_link_libraries(postlain_product_distribution_transaction_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_distribution_transaction COMMAND postlain_product_distribution_transaction_test)
  add_executable(postlain_product_phase03_completion_test application/phase03_completion_test.cpp)
  target_link_libraries(postlain_product_phase03_completion_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_phase03_completion COMMAND postlain_product_phase03_completion_test)
  add_executable(postlain_product_entitlement_phase04_test application/entitlement_phase04_test.cpp)
  target_link_libraries(postlain_product_entitlement_phase04_test PRIVATE postlain::product_application)
  add_test(NAME postlain_product_entitlement_phase04 COMMAND postlain_product_entitlement_phase04_test)

  get_property(_postlain_product_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
  foreach(_target IN LISTS _postlain_product_targets)
    if(_target MATCHES "^postlain_product_.*_test$")
      if(MSVC)
        target_compile_options(${_target} PRIVATE /W4 /permissive-)
      else()
        target_compile_options(${_target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
      endif()
    endif()
  endforeach()
endif()
