# Copyright (C) 2026 RF StateSide LLC; SPDX-License-Identifier: AGPL-3.0-or-later
# One target registration is the authoritative regression inventory.
function(ray_test name group)
    set(credential_options)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND "CREDENTIALS" IN_LIST ARGN)
        list(APPEND credential_options --credentials)
    endif()
    set(resource_target raynmea_test_resources)
    if("APPLICATION_RESOURCES" IN_LIST ARGN)
        set(resource_target raynmea_app_resources)
    endif()
    qt_add_executable(${name} EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tests/${name}.cpp" $<TARGET_OBJECTS:${resource_target}>)
    target_link_libraries(${name} PRIVATE raynmea_test_objects)
    set_target_properties(${name} PROPERTIES AUTOUIC OFF WIN32_EXECUTABLE FALSE)
    target_compile_definitions(${name} PRIVATE QT_TESTCASE_SOURCEDIR="${PROJECT_SOURCE_DIR}/tests")
    add_test(NAME ${name} COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name ${name} --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}" --sdl-root "${SDL2_ROOT}" ${credential_options} -- $<TARGET_FILE:${name}>)
    set_tests_properties(${name} PROPERTIES LABELS "${group};synthetic" TIMEOUT 180 REQUIRED_FILES "$<TARGET_FILE:${name}>")
    if("CREDENTIALS" IN_LIST ARGN)
        set_property(TEST ${name} APPEND PROPERTY LABELS credentials)
        if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
            set_property(TEST ${name} APPEND PROPERTY LABELS "unit;credential-double")
        endif()
    endif()
    if(NOT TARGET ray_tests_${group})
        add_custom_target(ray_tests_${group})
    endif()
    add_dependencies(ray_tests_${group} ${name})
endfunction()
get_filename_component(RAY_QT_ROOT "${Qt6_DIR}/../../.." ABSOLUTE)
add_test(NAME audit_documentation_policy COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/scripts/check-audit-policy.py")
set_tests_properties(audit_documentation_policy PROPERTIES LABELS "documentation;release" TIMEOUT 60)
add_test(NAME deployment_workflow_tests COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/deployment_workflow_tests.py")
set_tests_properties(deployment_workflow_tests PROPERTIES LABELS "deployment;synthetic" TIMEOUT 60)
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    qt_add_executable(deployment_profile_probe EXCLUDE_FROM_ALL
        deployment_profile_probe.cpp "${PROJECT_SOURCE_DIR}/src/credentialstore.cpp")
    target_include_directories(deployment_profile_probe PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(deployment_profile_probe PRIVATE Qt6::Core)
    if(WIN32)
        target_link_libraries(deployment_profile_probe PRIVATE advapi32)
    endif()
    add_test(NAME deployment_profile_tests COMMAND "${Python3_EXECUTABLE}" -B
        "${PROJECT_SOURCE_DIR}/tests/deployment_profile_tests.py" $<TARGET_FILE:deployment_profile_probe>)
    set_tests_properties(deployment_profile_tests PROPERTIES LABELS "settings;deployment" TIMEOUT 60
        REQUIRED_FILES "$<TARGET_FILE:deployment_profile_probe>")
endif()
ray_test(public_release_tests widgets)
add_test(NAME online_help_tests COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/online_help_tests.py")
set_tests_properties(online_help_tests PROPERTIES LABELS "documentation;help" TIMEOUT 90)
ray_test(update_tests widgets)
ray_test(about_tests widgets)
ray_test(support_checkout_tests widgets)
ray_test(help_tests help)
ray_test(cmake_parity_tests cmake APPLICATION_RESOURCES)
ray_test(bundled_content_tests templates APPLICATION_RESOURCES)
add_test(NAME bundled_resource_catalog COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name bundled_resource_catalog
    --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}"
    --sdl-root "${SDL2_ROOT}" -- $<TARGET_FILE:raynmea_bundled_content_probe>)
set_tests_properties(bundled_resource_catalog PROPERTIES LABELS "templates;resources" TIMEOUT 60
    REQUIRED_FILES "$<TARGET_FILE:raynmea_bundled_content_probe>")
ray_test(cmake_startup_smoke cmake)
ray_test(acceptance_followup_tests widgets)
ray_test(actisense_policy_tests transport)
ray_test(actisense_tests transport)
ray_test(ydnu_tests transport)
ray_test(can_heartbeat_tests transport)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(can_heartbeat_tests PRIVATE "-Wl,--wrap=clock_gettime")
endif()
ray_test(ais_movement_tests ais)
ray_test(ais_part_b_tests ais)
ray_test(ais_position_tests ais)
ray_test(ais_publishing_tests ais CREDENTIALS)
ray_test(ais_static_tests ais)
ray_test(app_data_tests layout)
ray_test(application_lifecycle_tests layout)
ray_test(autopilot_multiplier_tests navigation)
ray_test(autopilot_multiplier_ui_tests navigation)
ray_test(coordinate_precision_tests navigation)
ray_test(depth_electrical_tests generators)
ray_test(desktop_presentation_tests widgets)
ray_test(device_diagnostics_tests transport)
ray_test(device_discovery_tests transport)
ray_test(editable_resources_tests layout)
ray_test(engineering_correctness_tests widgets)
ray_test(ui_wording_tests widgets)
ray_test(ui_polish_tests widgets)
ray_test(input_validation_tests widgets)
ray_test(engine_profile_editor_tests layout)
ray_test(environment_motion_tests weather)
ray_test(environment_output_tests weather)
ray_test(existing_functionality_repair_tests widgets)
ray_test(expansion_tests widgets)
ray_test(gamecontroller_tests generators)
ray_test(gamepad_application_tests generators)
ray_test(generator_workflow_tests generators)
ray_test(heading_timestamp_tests ais)
ray_test(instrument_application_tests widgets)
ray_test(instrument_tests widgets)
ray_test(layout_correctness_tests layout)
ray_test(layout_destruction_tests layout)
ray_test(layout_identity_close_tests layout)
ray_test(layout_save_tests layout)
ray_test(layout_tests layout)
ray_test(live_instrument_tests widgets)
ray_test(logging_tests widgets)
ray_test(mode_viewer_entry_tests layout)
ray_test(model_tests widgets)
ray_test(modeless_setup_tests widgets CREDENTIALS)
ray_test(navigation_statistics_tests navigation)
ray_test(navigation_tests navigation)
ray_test(network_can_tests transport CREDENTIALS)
ray_test(nmea0183_compatibility_tests transport)
ray_test(nmea0183_handler_tests transport)
ray_test(noaa_diagnostics_tests weather)
ray_test(object_tree_precision_tests widgets)
ray_test(object_tree_tests widgets)
ray_test(proprietary_diagnostics_tests transport)
ray_test(readiness_application_tests transport)
ray_test(responsive_layout_tests widgets)
ray_test(route_import_tests navigation)
ray_test(route_export_tests navigation)
ray_test(route_import_ui_tests navigation)
ray_test(route_service_tests navigation)
ray_test(route_transport_tests navigation)
ray_test(rx_correctness_tests widgets)
ray_test(rx_identity_tests widgets)
ray_test(sender_lifecycle_tests transport)
ray_test(sending_controls_tests transport CREDENTIALS)
ray_test(serial_port_discovery_tests transport)
ray_test(settings_units_tests settings CREDENTIALS)
ray_test(signalk_application_tests signalk CREDENTIALS)
ray_test(signalk_setup_application_tests signalk CREDENTIALS)
ray_test(signalk_setup_tests signalk)
ray_test(signalk_tests signalk)
ray_test(slcan_tx_tests transport)
ray_test(socketcan_session_tests transport)
ray_test(template_authoring_tests layout)
ray_test(template_dispatch_tests layout)
ray_test(tooltip_tests widgets)
ray_test(usb_can_setup_tests transport)
ray_test(vessel_electrical_tests generators)
ray_test(vessel_setup_fuel_tests generators)
ray_test(waveshare_rx_tests transport)
ray_test(waveshare_tx_tests transport)
ray_test(weather_movement_tests weather)
ray_test(weather_refresh_tests weather)
ray_test(weather_tests weather CREDENTIALS)
ray_test(widget_layout_tests widgets)
ray_test(widget_selector_tests widgets)
ray_test(windlass_status_tests widgets)
ray_test(xte_sample_tests navigation)
if(WIN32)
    foreach(variant windows_timing_tests windows_rollover_tests)
        add_executable(${variant} EXCLUDE_FROM_ALL windows_timing_tests.cpp "${NMEA2000_ROOT}/src/N2kTimer.cpp")
        target_include_directories(${variant} PRIVATE "${NMEA2000_ROOT}/src")
        set_target_properties(${variant} PROPERTIES AUTOMOC OFF AUTOUIC OFF)
        if(variant STREQUAL "windows_rollover_tests")
            target_compile_definitions(${variant} PRIVATE TEST_ROLLOVER)
        else()
            target_sources(${variant} PRIVATE "${PROJECT_SOURCE_DIR}/src/windows_millis.cpp")
        endif()
        add_test(NAME ${variant} COMMAND ${variant})
        set_tests_properties(${variant} PROPERTIES LABELS "timing;windows" TIMEOUT 20 REQUIRED_FILES "$<TARGET_FILE:${variant}>")
    endforeach()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    ray_test(socketcan_native_tests socketcan)
    target_link_options(socketcan_native_tests PRIVATE "-Wl,--wrap=socket,--wrap=ioctl,--wrap=bind,--wrap=fcntl,--wrap=close,--wrap=read,--wrap=__read_chk,--wrap=write,--wrap=select,--wrap=clock_gettime")
    add_test(NAME socketcan_route_service_tests COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name socketcan_route_service_tests
        --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}"
        --sdl-root "${SDL2_ROOT}" -- $<TARGET_FILE:socketcan_native_tests> route)
    set_tests_properties(socketcan_route_service_tests PROPERTIES LABELS "socketcan;navigation;synthetic"
        TIMEOUT 180 REQUIRED_FILES "$<TARGET_FILE:socketcan_native_tests>")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    ray_test(macos_credential_unit_tests credentials)
    set_property(TEST macos_credential_unit_tests APPEND PROPERTY LABELS "unit;macos;credential-double")
    # Credential-only slots avoid unrelated interactive Layout acceptance flows.
    add_test(NAME macos_credential_setup_tests COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name settings_units_tests
        --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}"
        --sdl-root "${SDL2_ROOT}" -- $<TARGET_FILE:settings_units_tests>
        credentialCreateReplaceRemoveAndFailedWrite credentialSaveCancelFailureAndRestart
        macosBackendFailureRollsBackAndPreservesSettings macosUnavailableReadDoesNotOverwriteCredentials)
    set_tests_properties(macos_credential_setup_tests PROPERTIES LABELS "macos;credentials;unit;credential-double;settings"
        TIMEOUT 90 REQUIRED_FILES "$<TARGET_FILE:settings_units_tests>")
    option(RAYNMEA_ENABLE_MACOS_KEYCHAIN_INTEGRATION "Explicitly opt in to owned disposable file-Keychain qualification" OFF)
    if(RAYNMEA_ENABLE_MACOS_KEYCHAIN_INTEGRATION)
        qt_add_executable(macos_keychain_integration_tests EXCLUDE_FROM_ALL
            macos_keychain_integration_tests.cpp
            "${PROJECT_SOURCE_DIR}/src/credentialstore.cpp"
            "${PROJECT_SOURCE_DIR}/src/credentialstore_macos.cpp")
        target_compile_definitions(macos_keychain_integration_tests PRIVATE RAYNMEA_TESTING RAYNMEA_MACOS_KEYCHAIN_INTEGRATION)
        target_include_directories(macos_keychain_integration_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
        target_link_libraries(macos_keychain_integration_tests PRIVATE Qt6::Core Qt6::Test "-framework Security" "-framework CoreFoundation")
        set_target_properties(macos_keychain_integration_tests PROPERTIES AUTOUIC OFF)
        add_test(NAME macos_keychain_integration_tests COMMAND "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name macos_keychain_integration_tests
            --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}"
            -- $<TARGET_FILE:macos_keychain_integration_tests>)
        set_tests_properties(macos_keychain_integration_tests PROPERTIES LABELS "macos;credentials;integration;disposable-keychain"
            TIMEOUT 60 REQUIRED_FILES "$<TARGET_FILE:macos_keychain_integration_tests>")
    endif()
    qt_add_executable(macos_profile_probe EXCLUDE_FROM_ALL macos_profile_probe.cpp)
    target_include_directories(macos_profile_probe PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(macos_profile_probe PRIVATE Qt6::Core)
    add_test(NAME macos_development_profile_tests COMMAND "${Python3_EXECUTABLE}" -B
        "${PROJECT_SOURCE_DIR}/tests/macos_development_profile_tests.py" $<TARGET_FILE:macos_profile_probe>)
    set_tests_properties(macos_development_profile_tests PROPERTIES LABELS "settings;macos" TIMEOUT 60
        REQUIRED_FILES "$<TARGET_FILE:macos_profile_probe>")
    foreach(variant macos_timing_tests macos_rollover_tests)
        add_executable(${variant} EXCLUDE_FROM_ALL macos_timing_tests.cpp "${NMEA2000_ROOT}/src/N2kTimer.cpp")
        target_include_directories(${variant} PRIVATE "${NMEA2000_ROOT}/src" "${PROJECT_SOURCE_DIR}/src")
        set_target_properties(${variant} PROPERTIES AUTOMOC OFF AUTOUIC OFF)
        if(variant STREQUAL "macos_rollover_tests")
            target_compile_definitions(${variant} PRIVATE TEST_ROLLOVER)
        else()
            target_sources(${variant} PRIVATE "${PROJECT_SOURCE_DIR}/src/macos_millis.cpp")
        endif()
        add_test(NAME ${variant} COMMAND ${variant})
        set_tests_properties(${variant} PROPERTIES LABELS "timing;macos" TIMEOUT 20 REQUIRED_FILES "$<TARGET_FILE:${variant}>")
    endforeach()
endif()
set(ray_helpers create_test_layout network_can_peer help_manual_capture)
if(WIN32)
    # This existing owner fixture uses process-local HKCU isolation.
    list(APPEND ray_helpers route_acceptance_fixture)
endif()
foreach(helper IN LISTS ray_helpers)
    qt_add_executable(${helper} EXCLUDE_FROM_ALL ${helper}.cpp $<TARGET_OBJECTS:raynmea_test_resources>)
    target_link_libraries(${helper} PRIVATE raynmea_test_objects)
    set_target_properties(${helper} PROPERTIES WIN32_EXECUTABLE FALSE)
endforeach()
qt_add_executable(RayNmeaSimulator-isolated EXCLUDE_FROM_ALL isolated_main.cpp $<TARGET_OBJECTS:raynmea_test_resources>)
target_link_libraries(RayNmeaSimulator-isolated PRIVATE raynmea_test_objects)
set_target_properties(RayNmeaSimulator-isolated PROPERTIES WIN32_EXECUTABLE FALSE)
foreach(mode isolated production)
    qt_add_executable(settings_probe_${mode} EXCLUDE_FROM_ALL settings_probe.cpp)
    target_include_directories(settings_probe_${mode} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(settings_probe_${mode} PRIVATE Qt6::Core)
    if(mode STREQUAL "isolated")
        target_compile_definitions(settings_probe_${mode} PRIVATE RAYNMEA_TESTING)
    else()
        target_compile_definitions(settings_probe_${mode} PRIVATE SETTINGS_PRODUCTION_PROBE)
    endif()
endforeach()
add_test(NAME settings_isolation_tests COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name settings_isolation_tests --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}" --sdl-root "${SDL2_ROOT}" -- "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/settings_isolation_tests.py" --isolated $<TARGET_FILE:settings_probe_isolated> --production $<TARGET_FILE:settings_probe_production>)
set_tests_properties(settings_isolation_tests PROPERTIES LABELS settings TIMEOUT 60 REQUIRED_FILES "$<TARGET_FILE:settings_probe_isolated>;$<TARGET_FILE:settings_probe_production>")
add_dependencies(ray_tests_settings settings_probe_isolated settings_probe_production)
foreach(script dependency_verification_tests dependency_provisioning_tests sdl2_macos_provisioning_tests network_bridge_tests linux_desktop_registration_tests)
    add_test(NAME ${script} COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/${script}.py")
    set_tests_properties(${script} PROPERTIES LABELS "python;synthetic" TIMEOUT 60 ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1;RAYNMEA_TEST_DEPS_ROOT=${DEPS_ROOT}")
endforeach()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME credential_isolation_tests COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/credential_isolation_tests.py" --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}")
    set_tests_properties(credential_isolation_tests PROPERTIES LABELS "credentials;python;synthetic" TIMEOUT 90 ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")
endif()

# Focused theme qualification reuses the desktop binary without unrelated
# screen-geometry assertions, which are covered by desktop_presentation_tests.
add_test(NAME theme_presentation_tests COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name desktop_presentation_tests
    --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}"
    --sdl-root "${SDL2_ROOT}" -- $<TARGET_FILE:desktop_presentation_tests>
    applicationIconAndTextOnlyTabs candidateCatalogAndResources systemRestoresPlatform
    unchangedSeedUpgradeAndOwnerPreservation systemClearsDescendantPaletteOverrides
    candidatePreferenceSurvivesRecreation externalThemeSetupSelection themeDiscoveryAndPrecedence
    themeAndMenuIntegration liveThemeReloadAndCancel controlsGallery)
set_tests_properties(theme_presentation_tests PROPERTIES LABELS "widgets;themes;synthetic"
    TIMEOUT 180 REQUIRED_FILES "$<TARGET_FILE:desktop_presentation_tests>")
add_custom_target(ray_tests_themes DEPENDS desktop_presentation_tests editable_resources_tests)

# Small real-source catalog target for Debug/Release parity without compiling
# the complete application test object library in a Release qualification.
qt_add_executable(theme_catalog_tests EXCLUDE_FROM_ALL theme_catalog_tests.cpp
    "${PROJECT_SOURCE_DIR}/src/themes.cpp" "${PROJECT_SOURCE_DIR}/src/apppaths.cpp"
    "${PROJECT_SOURCE_DIR}/src/helper.cpp" $<TARGET_OBJECTS:raynmea_test_resources>)
target_include_directories(theme_catalog_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(theme_catalog_tests PRIVATE RAYNMEA_TESTING
    APP_COMPANY="RFStateSide" APP_NAME="RayNmeaSimulator"
    QT_TESTCASE_SOURCEDIR="${PROJECT_SOURCE_DIR}/tests")
target_link_libraries(theme_catalog_tests PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::SerialPort Qt6::Xml Qt6::Test)
set_target_properties(theme_catalog_tests PROPERTIES AUTOUIC OFF WIN32_EXECUTABLE FALSE)
add_test(NAME theme_catalog_tests COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/scripts/run-cmake-test.py" --name theme_catalog_tests
    --root "${PROJECT_SOURCE_DIR}" --build "${CMAKE_BINARY_DIR}" --qt-root "${RAY_QT_ROOT}"
    -- $<TARGET_FILE:theme_catalog_tests>)
set_tests_properties(theme_catalog_tests PROPERTIES LABELS "widgets;themes;synthetic"
    TIMEOUT 90 REQUIRED_FILES "$<TARGET_FILE:theme_catalog_tests>")
add_dependencies(ray_tests_themes theme_catalog_tests)

add_test(NAME update_metadata_tests COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/update_metadata_tests.py")
set_tests_properties(update_metadata_tests PROPERTIES LABELS "deployment;updates" TIMEOUT 60)

add_test(NAME source_delivery_tests COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/source_delivery_tests.py")
set_tests_properties(source_delivery_tests PROPERTIES LABELS "deployment;licensing" TIMEOUT 120)

add_test(NAME linux_prerequisite_tests COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/linux_prerequisite_tests.py")
set_tests_properties(linux_prerequisite_tests PROPERTIES LABELS "deployment;synthetic" TIMEOUT 60)

add_test(NAME repackaging_tests COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/repackaging_tests.py")
set_tests_properties(repackaging_tests PROPERTIES LABELS "deployment;licensing" TIMEOUT 180)

add_test(NAME release_support_tests COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/release_support_tests.py")
set_tests_properties(release_support_tests PROPERTIES LABELS "deployment;licensing" TIMEOUT 240)

add_test(NAME linux_installer_launcher_tests COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/linux_installer_launcher_tests.py")
set_tests_properties(linux_installer_launcher_tests PROPERTIES LABELS "deployment;synthetic" TIMEOUT 60)
