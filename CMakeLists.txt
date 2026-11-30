cmake_minimum_required(VERSION 3.20)

project(TimedRestaurant VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(APP_NAME TimedRestaurant)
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
    src/core/EnvironmentInfo.cpp
    src/core/EnvironmentInfo.h
)
target_include_directories(restaurant_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(restaurant_core PUBLIC cxx_std_17)
target_compile_definitions(restaurant_core PUBLIC
    RESTAURANT_ENABLE_NETWORKING=$<BOOL:${RESTAURANT_ENABLE_NETWORKING}>
)
enable_team_warnings(restaurant_core)

set(GAME_SOURCES
    src/app/AppDelegate.cpp
    src/app/AppDelegate.h
    src/presentation/SmokeScene.cpp
    src/presentation/SmokeScene.h
)

if(WINDOWS)
    list(APPEND GAME_SOURCES
        src/platform/win32/main.cpp
        src/platform/win32/main.h
    )
endif()

add_executable(${APP_NAME} ${GAME_SOURCES})
target_link_libraries(${APP_NAME} PRIVATE cocos2d restaurant_core)
target_include_directories(${APP_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/app"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/presentation"
    "${COCOS2DX_ROOT_PATH}/cocos/audio/include"
)
target_compile_features(${APP_NAME} PRIVATE cxx_std_17)
enable_team_warnings(${APP_NAME})

setup_cocos_app_config(${APP_NAME})
if(WINDOWS)
    cocos_copy_target_dll(${APP_NAME})
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(core_tests tests/unit/EnvironmentInfoTests.cpp)
    target_link_libraries(core_tests PRIVATE restaurant_core)
    target_compile_features(core_tests PRIVATE cxx_std_17)
    enable_team_warnings(core_tests)
    add_test(NAME core.environment_info COMMAND core_tests)
endif()
