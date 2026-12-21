cmake_minimum_required(VERSION 3.24)
project(MGS5VR VERSION 0.1.0 LANGUAGES C CXX ASM_MASM)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "MGS5VR requires Windows x64")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
set(DYNAMIC_LOADER OFF CACHE BOOL "" FORCE)
set(BUILD_API_LAYERS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_CONFORMANCE_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(openxr GIT_REPOSITORY https://github.com/KhronosGroup/OpenXR-SDK.git
  GIT_TAG 977f6675bc0057d5a54ed290cb5c71c699b1c0ab)
FetchContent_Declare(minhook GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
  GIT_TAG c3fcafdc10146beb5919319d0683e44e3c30d537)
FetchContent_MakeAvailable(openxr minhook)
add_library(mgs5vr_core STATIC
  src/arm_ik.cpp
  src/cabin_models.cpp
  src/cabin_props.cpp
  src/cabin_studio.cpp
  src/control_prompts.cpp
  src/controls.cpp
  src/body_draw.cpp
  src/field_gear.cpp
  src/manual_reload.cpp
  src/controls_editor.cpp
  src/core.cpp
  src/head_camera.cpp
  src/idroid_rig.cpp
  src/input_bridge.cpp
  src/native_controls.cpp
  src/native_text_keyboard.cpp
  src/opening_selector.cpp
  src/optic_rig.cpp
  src/stereo.cpp
  src/wrist_kit.cpp
  src/wrist_selector.cpp
)
target_include_directories(mgs5vr_core PUBLIC include)
target_link_libraries(mgs5vr_core PUBLIC gdi32 user32)
target_compile_definitions(mgs5vr_core PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX)
add_library(mgs5vr_runtime STATIC
  src/animal_interaction.cpp
  src/cabin_cover.cpp
  src/cabin_studio_store.cpp
  src/controller_rig.cpp
  src/controls_panel_renderer.cpp
  src/eye_resampler.cpp
  src/forearm_visibility.cpp
  src/gpu_timing.cpp
  src/gz_recon.cpp
  src/gz_rig.cpp
  src/idroid_attachment.cpp
  src/idroid_effect_probe.cpp
  src/log.cpp
  src/mailbox.cpp
  src/motion_melee.cpp
  src/native_cover.cpp
  src/native_foot_stop.cpp
  src/native_performance.cpp
  src/native_text_input.cpp
  src/native_video.cpp
  src/optic_markers.cpp
  src/field_collection.cpp
  src/field_pickable.cpp
  src/optic_native_lighting_probe.cpp
  src/performance_bridge.asm
  src/player_visibility.cpp
  src/scene_capture.cpp
  src/small_animal.cpp
  src/ui_clip.cpp
  src/ui_renderer.cpp
  src/vehicle_weapon.cpp
  src/weather_effects.cpp
  src/xr_body_tracking.cpp
  src/xr_runtime.cpp
)
target_link_libraries(mgs5vr_runtime PUBLIC d3dcompiler bcrypt windowscodecs)
target_include_directories(mgs5vr_runtime PUBLIC include)
target_compile_definitions(mgs5vr_runtime PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX
  XR_USE_PLATFORM_WIN32 XR_USE_GRAPHICS_API_D3D11)
target_link_libraries(mgs5vr_runtime PUBLIC mgs5vr_core OpenXR::openxr_loader d3d11 dxgi winmm minhook mfplat mfreadwrite mfuuid ole32)
add_library(dinput8 SHARED
  src/camera_bridge.asm
  src/camera_consumer.cpp
  src/camera_observer.cpp
  src/capture_hook.cpp
  src/swapchain_dispatch.cpp
  src/dinput8.def
  src/gamepad_hook.cpp
  src/menu_surface.cpp
  src/native_actions.cpp
  src/optic_renderer.cpp
  src/process_exit.cpp
  src/proxy.cpp
  src/render_camera.cpp
  src/render_size.cpp
  src/retail_model.cpp
)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/native_cabin.lua src/native_presentation.lua src/native_god_mode.lua src/native_idroid_interruption.lua src/native_idroid_open.lua src/native_idroid_stow.lua)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/native_cabin.lua" MGS5VR_NATIVE_CABIN_LUA)
configure_file(src/native_cabin_script.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/native_cabin_script.hpp" @ONLY)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/native_presentation.lua" MGS5VR_NATIVE_PRESENTATION_LUA)
configure_file(src/native_presentation_script.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/native_presentation_script.hpp" @ONLY)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/native_god_mode.lua" MGS5VR_NATIVE_GOD_MODE_LUA)
configure_file(src/native_god_mode_script.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/native_god_mode_script.hpp" @ONLY)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/native_idroid_interruption.lua" MGS5VR_NATIVE_IDROID_INTERRUPTION_LUA)
configure_file(src/native_idroid_interruption_script.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/native_idroid_interruption_script.hpp" @ONLY)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/native_idroid_open.lua" MGS5VR_NATIVE_IDROID_OPEN_LUA)
configure_file(src/native_idroid_open_script.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/native_idroid_open_script.hpp" @ONLY)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/native_idroid_stow.lua" MGS5VR_NATIVE_IDROID_STOW_LUA)
configure_file(src/native_idroid_stow_script.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/native_idroid_stow_script.hpp" @ONLY)
target_include_directories(dinput8 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(dinput8 PRIVATE mgs5vr_runtime minhook bcrypt version d3dcompiler)
add_executable(mgs5vr_probe src/probe.cpp)
add_executable(mgs5vr_audio_capture tools/capture-game-audio.cpp)
target_compile_definitions(mgs5vr_audio_capture PRIVATE NTDDI_VERSION=0x0A00000A)
target_link_libraries(mgs5vr_audio_capture PRIVATE ole32 mmdevapi)
target_link_libraries(mgs5vr_probe PRIVATE mgs5vr_runtime)
enable_testing()
add_executable(mgs5vr_gear_contact_tests tests/gear_contact_tests.cpp tests/field_gear_simulation.cpp tests/manual_reload_tests.cpp src/retail_model.cpp)
target_include_directories(mgs5vr_gear_contact_tests PRIVATE include)
target_link_libraries(mgs5vr_gear_contact_tests PRIVATE mgs5vr_core bcrypt)
add_test(NAME body_gear_contact COMMAND mgs5vr_gear_contact_tests)
enable_language(RC)
configure_file(tools/launcher.rc.in "${CMAKE_CURRENT_BINARY_DIR}/launcher.rc" @ONLY)
add_executable(mgs5vr_launcher WIN32 tools/launcher.cpp "${CMAKE_CURRENT_BINARY_DIR}/launcher.rc")
set_target_properties(mgs5vr_launcher PROPERTIES OUTPUT_NAME "MGS5VR-Launcher" MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_compile_definitions(mgs5vr_launcher PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(mgs5vr_launcher PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/EHsc;/utf-8>")
target_link_libraries(mgs5vr_launcher PRIVATE gdiplus shlwapi shell32 comdlg32 ole32 advapi32 user32 gdi32)
target_link_options(mgs5vr_launcher PRIVATE /MANIFEST:NO)
add_test(NAME launcher_contracts COMMAND mgs5vr_launcher --self-test)
add_test(NAME launcher_native_ui COMMAND mgs5vr_launcher --ui-self-test)
add_test(NAME launcher_display_settings COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/launcher_display_tests.ps1")
add_test(NAME headset_launcher COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/headset_launcher_tests.ps1")
add_executable(mgs5vr_render_size_tests tests/render_size_tests.cpp src/render_size.cpp src/swapchain_dispatch.cpp src/log.cpp)
target_include_directories(mgs5vr_render_size_tests PRIVATE include)
target_compile_definitions(mgs5vr_render_size_tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(mgs5vr_render_size_tests PRIVATE /W4 /WX /permissive- /EHsc)
target_link_libraries(mgs5vr_render_size_tests PRIVATE minhook d3d11 dxgi user32)
add_test(NAME independent_render_window COMMAND mgs5vr_render_size_tests)
add_test(NAME ground_zeroes_render_window COMMAND mgs5vr_render_size_tests ground-zeroes)
add_test(NAME installer_safety COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/installer_tests.ps1")
find_program(MGS5VR_CSC csc.exe PATHS "$ENV{WINDIR}/Microsoft.NET/Framework64/v4.0.30319" REQUIRED NO_DEFAULT_PATH)
set(MGS5VR_IMPORT_EXE "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/mgs5vr_import.exe")
file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/tools/import-owned-assets.cs" MGS5VR_IMPORT_SOURCE)
file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/tools/import-reload-models.cs" MGS5VR_RELOAD_IMPORT_SOURCE)
file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/tools/import-cabin-actors.cs" MGS5VR_CABIN_IMPORT_SOURCE)
file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/tools/cabin-actor-data.cs" MGS5VR_CABIN_DATA_SOURCE)
string(REPLACE "/" "\\" MGS5VR_IMPORT_OUTPUT "${MGS5VR_IMPORT_EXE}")
add_custom_command(OUTPUT "${MGS5VR_IMPORT_EXE}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>"
  COMMAND "${CMAKE_COMMAND}" -E env --unset=LIB "${MGS5VR_CSC}" /nologo /target:exe /platform:x64 /optimize+ /warnaserror+
    "/out:${MGS5VR_IMPORT_OUTPUT}" "${MGS5VR_IMPORT_SOURCE}" "${MGS5VR_CABIN_IMPORT_SOURCE}" "${MGS5VR_CABIN_DATA_SOURCE}" "${MGS5VR_RELOAD_IMPORT_SOURCE}"
  DEPENDS tools/import-owned-assets.cs tools/import-cabin-actors.cs tools/cabin-actor-data.cs tools/import-reload-models.cs VERBATIM)
add_custom_target(mgs5vr_import ALL DEPENDS "${MGS5VR_IMPORT_EXE}")
add_test(NAME owned_asset_importer COMMAND "${MGS5VR_IMPORT_EXE}" --self-test)
add_test(NAME native_cabin_importer COMMAND "${MGS5VR_IMPORT_EXE}" --cabin-self-test)
add_test(NAME native_cabin_installer COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/cabin_installer_tests.ps1")
add_executable(mgs5vr_controls tools/controls-check.cpp)
target_link_libraries(mgs5vr_controls PRIVATE mgs5vr_core)
add_test(NAME controls_config COMMAND mgs5vr_controls --check "${CMAKE_CURRENT_SOURCE_DIR}/config/mgs5vr-controls.ini")
add_executable(mgs5vr_controls_tests tests/controls_tests.cpp)
target_link_libraries(mgs5vr_controls_tests PRIVATE mgs5vr_core)
add_test(NAME configurable_controls COMMAND mgs5vr_controls_tests)
add_executable(mgs5vr_controls_editor_tests tests/controls_editor_tests.cpp)
target_link_libraries(mgs5vr_controls_editor_tests PRIVATE mgs5vr_core)
target_compile_options(mgs5vr_controls_editor_tests PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
add_test(NAME headset_controls_editor COMMAND mgs5vr_controls_editor_tests)
add_executable(mgs5vr_native_popup_tests tests/native_popup_observer_tests.cpp)
target_include_directories(mgs5vr_native_popup_tests PRIVATE include)
target_compile_options(mgs5vr_native_popup_tests PRIVATE /W4 /WX /permissive- /EHsc)
add_test(NAME native_popup_observation COMMAND mgs5vr_native_popup_tests)
add_executable(mgs5vr_prompt_trace_tests tests/prompt_trace_budget_tests.cpp)
target_include_directories(mgs5vr_prompt_trace_tests PRIVATE include)
target_compile_options(mgs5vr_prompt_trace_tests PRIVATE /W4 /WX /permissive- /EHsc)
add_test(NAME prompt_trace_budget COMMAND mgs5vr_prompt_trace_tests)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME workspace_transactions COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/workspace_tests.py")
add_test(NAME vr_regression_catalog COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/regression_catalog_tests.py")
set(MGS5VR_FIELDKIT_EXE "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/MGS5VR-FieldKit.exe")
add_custom_command(OUTPUT "${MGS5VR_FIELDKIT_EXE}"
  COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tools/build-launcher-3d.ps1" -OutputDir "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>"
  DEPENDS tools/launcher-3d.cs tools/build-launcher-3d.ps1 tools/icons/mgs5vr-config.ico VERBATIM)
file(GLOB_RECURSE MGS5VR_FIELDKIT_SOURCES CONFIGURE_DEPENDS tools/launcher-ui/* tools/field-guide/vendor/* tools/field-guide/assets/*)
list(APPEND MGS5VR_FIELDKIT_SOURCES docs/images/controls.png docs/images/field-header.svg docs/images/ARTWORK.md docs/COMMUNITY_VERIFICATION_2026-09-27.json tools/community_verification.py)
file(GLOB_RECURSE MGS5VR_AUDITED_SOURCES CONFIGURE_DEPENDS src/* include/*)
set(MGS5VR_FIELDKIT_CATALOG "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/launcher-ui/catalog.json")
add_custom_command(OUTPUT "${MGS5VR_FIELDKIT_CATALOG}"
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/build-launcher-ui.py" --output "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/launcher-ui" --checker "$<TARGET_FILE:mgs5vr_controls>"
  DEPENDS ${MGS5VR_FIELDKIT_SOURCES} ${MGS5VR_AUDITED_SOURCES} tools/build-launcher-ui.py tools/field-guide/audit_numeric_tuning.py tools/field-guide/controller-player.js config/mgs5vr-controls.ini config/mgs5vr.ini VERBATIM)
add_custom_target(mgs5vr_fieldkit ALL DEPENDS "${MGS5VR_FIELDKIT_EXE}" "${MGS5VR_FIELDKIT_CATALOG}")
add_dependencies(mgs5vr_fieldkit mgs5vr_controls)
add_dependencies(mgs5vr_launcher mgs5vr_fieldkit)
add_test(NAME launcher_3d_settings_bridge COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/launcher_bridge_tests.ps1")
add_test(NAME simulator_session_ownership COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/simulator_session_ownership_tests.ps1")
add_test(NAME gameplay_bot_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_tests.py")
add_test(NAME gameplay_presentation COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_presentation_tests.py")
add_test(NAME gameplay_bot_session_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_session_tests.py")
add_test(NAME gameplay_bot_locomotion_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_locomotion_tests.py")
add_test(NAME gameplay_bot_navigation_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_navigation_tests.py")
add_test(NAME gameplay_bot_mortar_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_mortar_tests.py")
add_test(NAME gameplay_bot_showcase_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_showcase_tests.py")
add_test(NAME gameplay_bot_combat_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_combat_tests.py")
add_test(NAME gameplay_bot_bodies_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_bodies_tests.py")
add_test(NAME gameplay_bot_tactics_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_tactics_tests.py")
add_test(NAME gameplay_bot_cqc_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_cqc_tests.py")
add_test(NAME gameplay_bot_idroid_film_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_idroid_film_tests.py")
add_test(NAME gameplay_bot_binocular_presentation_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_binocular_presentation_tests.py")
add_test(NAME gameplay_bot_recon_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_recon_tests.py")
add_test(NAME gameplay_campaign_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_campaign_tests.py")
add_test(NAME gameplay_menu_variant_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/menu_coverage_variants_tests.py")
add_test(NAME gameplay_bot_idroid_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_bot_idroid_tests.py")
add_test(NAME gameplay_supervisor_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_supervisor_tests.py")
add_test(NAME gameplay_fieldkit_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_fieldkit_tests.py")
add_test(NAME gameplay_watch_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_watch_tests.py")
add_test(NAME field_kit_evidence COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/field_kit_evidence_tests.py")
add_test(NAME instructional_lesson_contracts COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_render_gameplay_lesson.py")
add_test(NAME effective_bindings_export COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bindings_export_tests.py" "$<TARGET_FILE:mgs5vr_controls>")
add_executable(mgs5vr_community_tests tests/community_tests.cpp)
target_link_libraries(mgs5vr_community_tests PRIVATE mgs5vr_core)
add_test(NAME community_regressions COMMAND mgs5vr_community_tests)
add_executable(mgs5vr_visibility_watchdog_tests tests/player_visibility_watchdog_tests.cpp)
target_link_libraries(mgs5vr_visibility_watchdog_tests PRIVATE mgs5vr_core)
add_test(NAME player_visibility_watchdog COMMAND mgs5vr_visibility_watchdog_tests)
add_executable(mgs5vr_paused_parts_tests tests/paused_parts_tests.cpp)
target_link_libraries(mgs5vr_paused_parts_tests PRIVATE mgs5vr_core)
add_test(NAME paused_modular_arms COMMAND mgs5vr_paused_parts_tests)
add_executable(mgs5vr_stale_demo_recovery_tests tests/stale_demo_recovery_tests.cpp)
target_link_libraries(mgs5vr_stale_demo_recovery_tests PRIVATE mgs5vr_core)
add_test(NAME stale_demo_recovery COMMAND mgs5vr_stale_demo_recovery_tests)
add_test(NAME launcher_settings_editor COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/settings_editor_tests.ps1")
add_test(NAME controls_editor_lifecycle COMMAND powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -STA -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/edit_controls_lifecycle_tests.ps1")
add_executable(mgs5vr_xr_body_tracking_tests tests/xr_body_tracking_tests.cpp)
target_link_libraries(mgs5vr_xr_body_tracking_tests PRIVATE mgs5vr_runtime)
add_test(NAME xr_body_tracking_contract COMMAND mgs5vr_xr_body_tracking_tests)

add_executable(mgs5vr_tests tests/core_tests.cpp)
target_link_libraries(mgs5vr_tests PRIVATE mgs5vr_core)
if(MSVC)
    # The single contract runner retains many camera snapshots on its stack.
    target_link_options(mgs5vr_tests PRIVATE /STACK:4194304)
endif()
add_test(NAME contracts COMMAND mgs5vr_tests)
add_executable(mgs5vr_studio_store_tests tests/cabin_studio_store_tests.cpp src/cabin_studio_store.cpp)
target_link_libraries(mgs5vr_studio_store_tests PRIVATE mgs5vr_core ole32 windowscodecs)
target_compile_options(mgs5vr_studio_store_tests PRIVATE /W4 /WX /permissive- /EHsc)
add_test(NAME cabin_studio_storage_recovery COMMAND "${CMAKE_COMMAND}" -E env
  "LOCALAPPDATA=${CMAKE_CURRENT_BINARY_DIR}/studio-store-test-data" "$<TARGET_FILE:mgs5vr_studio_store_tests>")
add_executable(mgs5vr_optic_lighting_probe_tests tests/optic_native_lighting_probe_tests.cpp)
target_link_libraries(mgs5vr_optic_lighting_probe_tests PRIVATE mgs5vr_core)
target_compile_options(mgs5vr_optic_lighting_probe_tests PRIVATE /W4 /WX /permissive- /EHsc)
add_test(NAME optic_lighting_source_contracts COMMAND mgs5vr_optic_lighting_probe_tests)
add_executable(mgs5vr_gpu_tests tests/gpu_tests.cpp)
target_link_libraries(mgs5vr_gpu_tests PRIVATE mgs5vr_runtime)
add_test(NAME d3d11_mailbox COMMAND mgs5vr_gpu_tests)
add_executable(mgs5vr_ui_clip_tests tests/ui_clip_tests.cpp)
target_link_libraries(mgs5vr_ui_clip_tests PRIVATE mgs5vr_runtime)
target_compile_options(mgs5vr_ui_clip_tests PRIVATE /W4 /WX /permissive- /EHsc)
add_test(NAME tracked_ui_canvas_clip COMMAND mgs5vr_ui_clip_tests)
add_executable(mgs5vr_proxy_tests tests/proxy_tests.cpp)
target_link_libraries(mgs5vr_proxy_tests PRIVATE dinput8 dxguid)
add_test(NAME system_dinput_forwarding COMMAND mgs5vr_proxy_tests)
add_executable(mgs5vr_camera_observer_tests tests/camera_observer_tests.cpp tests/optic_renderer_checks.cpp src/camera_observer.cpp src/camera_consumer.cpp src/render_camera.cpp src/optic_renderer.cpp src/retail_model.cpp src/menu_surface.cpp src/camera_bridge.asm)
target_link_libraries(mgs5vr_camera_observer_tests PRIVATE mgs5vr_runtime minhook d3dcompiler)
add_test(NAME camera_observer_passthrough COMMAND mgs5vr_camera_observer_tests)
add_executable(mgs5vr_process_exit_tests tests/process_exit_tests.cpp src/process_exit.cpp)
target_link_libraries(mgs5vr_process_exit_tests PRIVATE mgs5vr_runtime minhook)
add_test(NAME process_exit_cleanup COMMAND mgs5vr_process_exit_tests)
add_executable(mgs5vr_performance_tests tests/performance_tests.cpp tests/performance_fixture.asm)
target_link_libraries(mgs5vr_performance_tests PRIVATE mgs5vr_runtime)
add_test(NAME native_frame_rate_adapter COMMAND mgs5vr_performance_tests)
add_executable(mgs5vr_native_video_timing_tests tests/native_video_timing_tests.cpp)
target_include_directories(mgs5vr_native_video_timing_tests PRIVATE include)
target_compile_options(mgs5vr_native_video_timing_tests PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
add_test(NAME native_video_timing COMMAND mgs5vr_native_video_timing_tests)
add_executable(mgs5vr_idroid_attachment_tests tests/idroid_attachment_tests.cpp)
target_include_directories(mgs5vr_idroid_attachment_tests PRIVATE include)
target_compile_options(mgs5vr_idroid_attachment_tests PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
add_test(NAME native_idroid_attachment COMMAND mgs5vr_idroid_attachment_tests)
add_executable(mgs5vr_cover_probe_tests tests/cover_probe_tests.cpp)
target_include_directories(mgs5vr_cover_probe_tests PRIVATE include)
target_compile_options(mgs5vr_cover_probe_tests PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
add_test(NAME native_cover_probe_contracts COMMAND mgs5vr_cover_probe_tests)
add_executable(mgs5vr_native_input_delivery_tests tests/native_input_delivery_tests.cpp)
target_include_directories(mgs5vr_native_input_delivery_tests PRIVATE include)
target_compile_options(mgs5vr_native_input_delivery_tests PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
add_test(NAME native_input_delivery_contracts COMMAND mgs5vr_native_input_delivery_tests)
foreach(t mgs5vr_core mgs5vr_runtime dinput8 mgs5vr_probe mgs5vr_controls mgs5vr_controls_tests mgs5vr_community_tests mgs5vr_tests mgs5vr_gpu_tests mgs5vr_proxy_tests mgs5vr_camera_observer_tests mgs5vr_process_exit_tests mgs5vr_performance_tests)
  target_compile_options(${t} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/EHsc;/utf-8>")
endforeach()
install(TARGETS dinput8 mgs5vr_probe mgs5vr_controls mgs5vr_launcher RUNTIME DESTINATION . COMPONENT MGS5VR)
install(PROGRAMS "${MGS5VR_IMPORT_EXE}" DESTINATION . COMPONENT MGS5VR)
install(PROGRAMS "${MGS5VR_FIELDKIT_EXE}" DESTINATION . COMPONENT MGS5VR)
install(FILES "${MGS5VR_FIELDKIT_EXE}.config" "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/Microsoft.Web.WebView2.Core.dll" "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/Microsoft.Web.WebView2.WinForms.dll" "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/WebView2Loader.dll" DESTINATION . COMPONENT MGS5VR)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/WebView2-LICENSE.txt" DESTINATION licenses COMPONENT MGS5VR)
install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/launcher-ui/" DESTINATION launcher-ui COMPONENT MGS5VR)
install(FILES config/mgs5vr.ini config/mgs5vr-controls.ini README.md LICENSE CONTRIBUTING.md Install.cmd Uninstall.cmd Edit-Controls.cmd Launch-Headset.cmd DESTINATION . COMPONENT MGS5VR)
install(FILES config/mgs5vr.ini config/mgs5vr-controls.ini DESTINATION config COMPONENT MGS5VR)
install(FILES tools/icons/mgs5vr-game.ico tools/icons/mgs5vr-config.ico DESTINATION icons COMPONENT MGS5VR)
install(DIRECTORY assets/fonts/permanent-marker DESTINATION assets/fonts COMPONENT MGS5VR)
install(DIRECTORY assets/controls DESTINATION assets COMPONENT MGS5VR)
install(DIRECTORY docs/ DESTINATION docs COMPONENT MGS5VR FILES_MATCHING PATTERN "*.md" PATTERN "*.png" PATTERN "*.svg" PATTERN "*.json")
install(FILES tools/install.ps1 tools/uninstall.ps1 tools/setup.ps1 tools/launch-simulator.ps1 tools/launch-steam-simulator.ps1 tools/simulator-session-ownership.psm1 tools/launch-headset.ps1 tools/edit-controls.ps1 tools/launcher-maintenance.ps1 tools/launcher-display.ps1 tools/native-actions.py DESTINATION tools COMPONENT MGS5VR)
install(FILES tools/install-cabin-actors.ps1 tools/pouch-assets.json DESTINATION tools COMPONENT MGS5VR)
install(FILES tools/edit-settings.ps1 tools/settings-store.psm1 tools/launcher-cli.ps1 DESTINATION tools COMPONENT MGS5VR)
install(FILES tools/launcher-bridge.ps1 DESTINATION tools COMPONENT MGS5VR)
install(FILES profiles/tpp-1.0.15.4.json profiles/gz-1.0.0.5.json DESTINATION profiles COMPONENT MGS5VR)
install(FILES "${openxr_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME OpenXR.txt COMPONENT MGS5VR)
install(FILES "${minhook_SOURCE_DIR}/LICENSE.txt" DESTINATION licenses RENAME MinHook.txt COMPONENT MGS5VR)
install(FILES licenses/MGSVFix.txt DESTINATION licenses COMPONENT MGS5VR)
install(FILES licenses/GzsTool.txt licenses/FtexTool.txt DESTINATION licenses COMPONENT MGS5VR)
install(FILES "${openxr_SOURCE_DIR}/src/external/jsoncpp/LICENSE" DESTINATION licenses RENAME JsonCpp.txt COMPONENT MGS5VR)
install(DIRECTORY "${openxr_SOURCE_DIR}/LICENSES/" DESTINATION licenses/OpenXR COMPONENT MGS5VR)
