cmake_minimum_required(VERSION 3.20)

project(TakeItEasy VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(APP_NAME TakeItEasy)
set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/external/cocos2d-x")

option(RESTAURANT_ENABLE_NETWORKING
    "Reserve the optional LAN collaboration module" OFF)

function(enable_team_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE
            -Wall -Wextra -Wpedantic)
    endif()
endfunction()

if(NOT EXISTS "${COCOS2DX_ROOT_PATH}/cocos/CMakeLists.txt")
    message(FATAL_ERROR
        "Cocos2d-x 4.0 is missing. Run tools/bootstrap-engine.ps1 first.")
endif()

set(CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules/")
include(CocosBuildSet)
add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")

# Cocos2d-x 4.0 uses legacy Win32 window index names that are no longer
# exposed for modern 64-bit host compilers. Keep the engine submodule clean
# and translate those identifiers only while compiling the engine.
if(WINDOWS)
    target_compile_definitions(cocos2d PRIVATE
        GWL_WNDPROC=GWLP_WNDPROC
        GWL_USERDATA=GWLP_USERDATA
    )
endif()

add_library(restaurant_core STATIC
    src/core/BaselineLevels.cpp
    src/core/BaselineLevels.h
    src/core/EnvironmentInfo.cpp
    src/gameplay/EditableLevel.cpp
    src/gameplay/LevelStorage.cpp
    src/core/EnvironmentInfo.h
    src/core/GameEvent.h
    src/core/GameSnapshot.h
    src/core/GameTypes.h
    src/core/OrderBook.cpp
    src/core/OrderBook.h
    src/core/PlayerInventory.h
    src/core/RecipeBook.cpp
    src/core/RecipeBook.h
    src/core/ScoreManager.h
    src/core/Stations.cpp
    src/core/Stations.h
    src/gameplay/GameController.cpp
    src/gameplay/GameController.h
    resources/data/RestaurantRules.h
    src/shared/GameTypes.h
    src/shared/KitchenGeometry.cpp
    src/shared/KitchenLayout.cpp
    src/shared/KitchenLayout.h
    src/shared/StationDefinition.h
)
target_include_directories(restaurant_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(restaurant_core PUBLIC cxx_std_17)
target_link_libraries(restaurant_core PRIVATE ext_tinyxml2)
if(WINDOWS AND NOT BUILD_SHARED_LIBS)
    target_compile_definitions(restaurant_core PRIVATE CC_STATIC)
endif()
target_compile_definitions(restaurant_core PUBLIC
    RESTAURANT_ENABLE_NETWORKING=$<BOOL:${RESTAURANT_ENABLE_NETWORKING}>
)
enable_team_warnings(restaurant_core)

set(GAME_SOURCES
    src/presentation/audio/AudioManager.cpp
    src/app/AppDelegate.cpp
    src/app/AppDelegate.h
    src/presentation/logic/PresentationBridge.h
    src/presentation/logic/LivePresentationBridge.cpp
    src/presentation/map/FormalMapView.cpp
    src/presentation/map/FormalMapView.h
    src/presentation/scenes/LevelEditorScene.cpp
    src/presentation/scenes/RestaurantScene.cpp
    src/presentation/scenes/RestaurantTutorial.cpp
    src/presentation/scenes/RestaurantSmoke.cpp
    src/presentation/scenes/RestaurantScene.h
)

if(WINDOWS)
    enable_language(RC)
    list(APPEND GAME_SOURCES
        src/platform/win32/main.cpp
        src/platform/win32/main.h
        src/platform/win32/app.rc
        src/platform/win32/app.ico
    )
endif()

add_executable(${APP_NAME} ${GAME_SOURCES})
target_link_libraries(${APP_NAME} PRIVATE cocos2d restaurant_core)
target_include_directories(${APP_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/app"
    "${COCOS2DX_ROOT_PATH}/cocos/audio/include"
    "${COCOS2DX_ROOT_PATH}/external/tinyxml2"
)
target_compile_features(${APP_NAME} PRIVATE cxx_std_17)
enable_team_warnings(${APP_NAME})
if(MSVC)
    # 本机 VS2026 的 mspdbsrv 与编译器版本不一致；/Z7 保留源码调试信息。
    target_compile_options(${APP_NAME} PRIVATE $<$<CONFIG:Debug>:/Z7>)
    # 引擎预编译的 JPEG/WebP 请求静态 CRT，GLFW/PNG 请求发布版 CRT。
    # 仅游戏进程统一使用与引擎源码一致的 /MD 或 /MDd，启动器仍独立使用 /MT。
    target_link_options(${APP_NAME} PRIVATE /NODEFAULTLIB:LIBCMT
        $<$<CONFIG:Debug>:/NODEFAULTLIB:MSVCRT>)
endif()

setup_cocos_app_config(${APP_NAME})
set(RESTAURANT_APP_OUTPUT_SUBDIR "TakeItEasy" CACHE STRING
    "Executable subdirectory; can isolate a new build when an older EXE is open")
if(NOT RESTAURANT_APP_OUTPUT_SUBDIR STREQUAL "TakeItEasy")
    set_target_properties(${APP_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY
        "${CMAKE_BINARY_DIR}/bin/${RESTAURANT_APP_OUTPUT_SUBDIR}")
endif()
if(WINDOWS)
    target_link_libraries(${APP_NAME} PRIVATE xaudio2 ole32)
    cocos_copy_target_dll(${APP_NAME})
endif()

if(LINUX OR WINDOWS)
    set(GAME_RESOURCE_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/resources")
    cocos_get_resource_path(APP_RESOURCE_DIR ${APP_NAME})
    add_custom_target(restaurant_resources
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${GAME_RESOURCE_FOLDER}" "${APP_RESOURCE_DIR}"
        COMMENT "Copying TakeItEasy resources"
        VERBATIM)
    add_dependencies(${APP_NAME} restaurant_resources)
endif()

include(CTest)
if(WINDOWS)
    # 单文件交付启动器：静态链接 MSVC 运行库，游戏 ZIP 附加在程序末尾。
    add_executable(restaurant_self_extractor WIN32
        tools/packaging/self_extract.cpp
        src/platform/win32/app.rc
        src/platform/win32/app.ico)
    target_compile_features(restaurant_self_extractor PRIVATE cxx_std_17)
    set_property(TARGET restaurant_self_extractor PROPERTY MSVC_RUNTIME_LIBRARY
        "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(restaurant_self_extractor PRIVATE /utf-8)
    target_link_libraries(restaurant_self_extractor PRIVATE user32)
endif()
if(BUILD_TESTING)
    add_executable(core_tests tests/unit/EnvironmentInfoTests.cpp)
    target_link_libraries(core_tests PRIVATE restaurant_core)
    target_compile_features(core_tests PRIVATE cxx_std_17)
    enable_team_warnings(core_tests)
    add_test(NAME core.environment_info COMMAND core_tests)
    add_executable(game_interface_tests tests/unit/GameInterfaceTests.cpp)
    target_link_libraries(game_interface_tests PRIVATE restaurant_core)
    enable_team_warnings(game_interface_tests)
    add_test(NAME core.game_interface COMMAND game_interface_tests)
    add_executable(order_diversity_tests tests/unit/OrderDiversityTests.cpp)
    target_link_libraries(order_diversity_tests PRIVATE restaurant_core)
    enable_team_warnings(order_diversity_tests)
    add_test(NAME core.order_diversity COMMAND order_diversity_tests)
    add_executable(v23_recipe_tests tests/unit/V23RecipeTests.cpp)
    target_link_libraries(v23_recipe_tests PRIVATE restaurant_core)
    enable_team_warnings(v23_recipe_tests)
    add_test(NAME core.v23_recipes COMMAND v23_recipe_tests)
    add_executable(b1_feedback_tests
        tests/unit/B1FeedbackTests.cpp
        src/presentation/logic/LivePresentationBridge.cpp)
    target_link_libraries(b1_feedback_tests PRIVATE restaurant_core)
    enable_team_warnings(b1_feedback_tests)
    add_test(NAME core.b1_feedback COMMAND b1_feedback_tests)
    add_executable(kitchen_feedback_tests tests/unit/KitchenFeedbackTests.cpp)
    target_include_directories(kitchen_feedback_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(kitchen_feedback_tests PRIVATE cxx_std_17)
    enable_team_warnings(kitchen_feedback_tests)
    add_test(NAME presentation.b2_feedback COMMAND kitchen_feedback_tests)
    add_executable(score_tests tests/unit/ScoreTests.cpp)
    target_link_libraries(score_tests PRIVATE restaurant_core)
    enable_team_warnings(score_tests)
    add_test(NAME core.b3_score COMMAND score_tests)
    add_executable(coop_tests tests/unit/CoopTests.cpp)
    target_link_libraries(coop_tests PRIVATE restaurant_core)
    enable_team_warnings(coop_tests)
    add_test(NAME core.b4_coop COMMAND coop_tests)

    add_executable(level_editor_tests tests/unit/LevelEditorTests.cpp)
    target_link_libraries(level_editor_tests PRIVATE restaurant_core)
    enable_team_warnings(level_editor_tests)
    add_test(NAME core.level_editor COMMAND level_editor_tests)

    add_executable(dynamic_layout_tests tests/unit/DynamicLayoutTests.cpp)
    target_link_libraries(dynamic_layout_tests PRIVATE restaurant_core)
    enable_team_warnings(dynamic_layout_tests)
    add_test(NAME core.dynamic_layout COMMAND dynamic_layout_tests)

    add_executable(expansion_tests tests/unit/ExpansionTests.cpp)
    target_link_libraries(expansion_tests PRIVATE restaurant_core)
    enable_team_warnings(expansion_tests)
    add_test(NAME core.expansions COMMAND expansion_tests)
endif()
